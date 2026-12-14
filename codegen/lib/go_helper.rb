# frozen_string_literal: true

# Helpers for the Go (cgo) bindings generator.
#
# Conventions (see docs/go-bindings-plan.md):
# - `TWData*` is `[]byte`, `TWString*` is `string`, enums are `type X uint32`, classes are `*X`.
# - Nullable returns map to nil / empty value (no `(T, error)`): objects -> nil, data -> nil, string -> "".
# - A nullable string *parameter* is passed as NULL when the Go string is empty.
module GoHelper
  KEYWORDS = %w[
    break default func interface select case defer go map struct chan else goto package switch
    const fallthrough if range type continue for import return var
  ].freeze

  # Predeclared identifiers (and locals of generated code) that a parameter must not shadow,
  # because generated bodies use them for conversions.
  RESERVED = (KEYWORDS + %w[
    bool byte complex64 complex128 error float32 float64 int int8 int16 int32 int64 rune string
    uint uint8 uint16 uint32 uint64 uintptr true false iota nil append cap clear close complex
    copy delete imag len make max min new panic print println real recover
    o res runtime C unsafe
  ]).freeze

  # Go name of a header entity, e.g. `PrivateKey`.
  def self.entity_name(name)
    name.to_s
  end

  # `HDWallet` -> `hd_wallet`
  def self.snake_case(name)
    name.to_s.gsub(/([A-Z]+)([A-Z][a-z])/, '\1_\2').gsub(/([a-z\d])([A-Z])/, '\1_\2').downcase
  end

  # File name (without folder) of the generated Go file for an entity.
  def self.file_name(entity)
    "#{snake_case(entity.name)}_gen.go"
  end

  # Name of a parameter, avoiding Go keywords and shadowing of predeclared identifiers.
  def self.param_name(name)
    n = name.to_s
    n = n[0].downcase + n[1..] unless n.empty?
    RESERVED.include?(n) ? "#{n}_" : n
  end

  def self.params(parameters)
    parameters.map { |p| "#{param_name(p.name)} #{type(p.type)}" }.join(', ')
  end

  # Go type for a header type.
  def self.type(t)
    case t.name
    when :void then ''
    when :bool then 'bool'
    when :int then 'int32'
    when :size then 'uint'
    when :uint8 then 'uint8'
    when :uint16 then 'uint16'
    when :uint32 then 'uint32'
    when :uint64 then 'uint64'
    when :int8 then 'int8'
    when :int16 then 'int16'
    when :int32 then 'int32'
    when :int64 then 'int64'
    when :data then '[]byte'
    when :string then 'string'
    else
      if t.is_proto
        '[]byte'
      elsif t.is_enum
        t.name
      else
        "*#{t.name}"
      end
    end
  end

  # C type used to convert a Go scalar into a cgo argument.
  def self.c_scalar(t)
    {
      bool: 'C.bool', int: 'C.int', size: 'C.size_t',
      uint8: 'C.uint8_t', uint16: 'C.uint16_t', uint32: 'C.uint32_t', uint64: 'C.uint64_t',
      int8: 'C.int8_t', int16: 'C.int16_t', int32: 'C.int32_t', int64: 'C.int64_t'
    }[t.name]
  end

  def self.class_type?(t)
    t.name.is_a?(String) && !t.is_enum && !t.is_proto && (t.is_class || t.is_struct)
  end

  def self.data_type?(t)
    t.name == :data || t.is_proto
  end

  # Lines that convert a Go parameter into a C value. Returns [pre_lines, c_expression].
  # Temporary C objects are released with a `defer` in the pre lines.
  def self.argument(param)
    t = param.type
    n = param_name(param.name)
    c = "c#{n[0].upcase}#{n[1..]}"

    if data_type?(t)
      create = t.is_nullable ? "twNewDataOptional(#{n})" : "twNewData(#{n})"
      ["#{c} := #{create}", "defer twDeleteData(#{c})"].then { |pre| [pre, c] }
    elsif t.name == :string
      create = t.is_nullable ? "twNewStringOptional(#{n})" : "twNewString(#{n})"
      ["#{c} := #{create}", "defer twDeleteString(#{c})"].then { |pre| [pre, c] }
    elsif t.is_enum
      [[], "C.enum_TW#{t.name}(#{n})"]
    elsif class_type?(t)
      closed = %(panic("walletcore: closed #{t.name} passed as #{n}"))
      if t.is_nullable
        pre = ["var #{c} *C.struct_TW#{t.name}", "if #{n} != nil {", "\tif #{n}.ptr == nil {", "\t\t#{closed}", "\t}",
               "\t#{c} = #{n}.ptr", '}']
        [pre, c]
      else
        [["if #{n}.ptr == nil {", "\t#{closed}", '}'], "#{n}.ptr"]
      end
    else
      [[], "#{c_scalar(t)}(#{n})"]
    end
  end

  # Go expression converting a C call result `expr` into the Go return type.
  def self.result(t, expr)
    if data_type?(t)
      "twDataToBytes(#{expr})"
    elsif t.name == :string
      "twStringToGo(#{expr})"
    elsif t.is_enum
      "#{t.name}(#{expr})"
    elsif class_type?(t)
      "new#{t.name}(#{expr})"
    else
      "#{type(t)}(#{expr})"
    end
  end

  # Names of class-typed values that must stay alive until the C call returns.
  def self.keep_alive(receiver, parameters)
    names = parameters.select { |p| class_type?(p.type) }.map { |p| param_name(p.name) }
    names.unshift(receiver) if receiver
    names
  end

  # Converts doxygen `///` comment lines into Go `//` comment lines, with `indent` prefix.
  def self.comment(text, indent = '')
    lines = text.to_s.lines.map(&:strip).reject(&:empty?)
    lines.map { |l| "#{indent}// #{l.sub(%r{^/{2,3}\s?}, '')}".rstrip }.join("\n")
  end

  # Constructor name, e.g. `TWPrivateKeyCreateWithData` -> `NewPrivateKeyWithData`.
  def self.constructor?(entity, method)
    method.name.start_with?('Create') && method.return_type.is_class && method.return_type.name == entity.name
  end

  def self.constructor_name(entity, method)
    "New#{entity.name}#{method.name.sub(/^Create/, '')}"
  end

  # True when the class owns a C pointer that must be released with TW<Name>Delete.
  def self.deletable?(entity)
    entity.methods.any? { |m| m.name == 'Delete' }
  end

  # True when a Go type is generated for the class (it has instances).
  def self.instance_class?(entity)
    entity.class? && (deletable?(entity) || !entity.methods.empty? || !entity.properties.empty? ||
                      entity.static_methods.any? { |m| constructor?(entity, m) })
  end

  # Methods that become Go methods (the `Delete` method becomes `Close`).
  def self.instance_methods(entity)
    entity.methods.reject { |m| m.name == 'Delete' } + entity.properties
  end

  # Whether the generated file for `entity` uses `sync/atomic` (the `closed` flag of owned classes).
  def self.needs_atomic?(entity)
    entity.class? && deletable?(entity)
  end

  # Whether the generated file for `entity` uses the `runtime` package
  # (cleanup of owned pointers, or KeepAlive around calls).
  def self.needs_runtime?(entity)
    return true if entity.class? && (deletable?(entity) || !instance_methods(entity).empty?)

    all = entity.methods + entity.properties + entity.static_methods + entity.static_properties
    all.any? { |f| f.parameters.drop(f.static ? 0 : 1).any? { |p| class_type?(p.type) } }
  end

  # Raw type of an enum as Go type.
  def self.enum_type(entity)
    entity.raw_type ? type(entity.raw_type) : 'uint32'
  end

  # Resolves enum case values: explicit numbers are kept, missing ones continue from the previous.
  def self.enum_values(entity)
    next_value = 0
    entity.cases.map do |c|
      value = c.value.nil? ? next_value : Integer(c.value.to_s)
      next_value = value + 1
      [c, value]
    end
  end

  def self.enum_has_strings?(entity)
    !entity.cases.empty? && entity.cases.all? { |c| !c.string.nil? }
  end
end
