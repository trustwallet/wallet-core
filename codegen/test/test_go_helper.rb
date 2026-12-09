# frozen_string_literal: true

require 'go_helper'
require 'enum_decl'
require 'entity_decl'
require 'function_decl'
require 'type_decl'
require 'test/unit'

class GoHelperTest < Test::Unit::TestCase
  def test_snake_case
    assert_equal('private_key', GoHelper.snake_case('PrivateKey'))
    assert_equal('hd_wallet', GoHelper.snake_case('HDWallet'))
    assert_equal('base58', GoHelper.snake_case('Base58'))
    assert_equal('bitcoin_sig_hash_type', GoHelper.snake_case('BitcoinSigHashType'))
  end

  def test_param_name
    assert_equal('publicKey', GoHelper.param_name('publicKey'))
    assert_equal('type_', GoHelper.param_name('type'))
    assert_equal('string_', GoHelper.param_name('string'))
    assert_equal('o_', GoHelper.param_name('o'))
  end

  def test_type
    assert_equal('bool', GoHelper.type(TypeDecl.new(name: :bool)))
    assert_equal('int32', GoHelper.type(TypeDecl.new(name: :int)))
    assert_equal('uint', GoHelper.type(TypeDecl.new(name: :size)))
    assert_equal('[]byte', GoHelper.type(TypeDecl.new(name: :data)))
    assert_equal('string', GoHelper.type(TypeDecl.new(name: :string)))
    assert_equal('CoinType', GoHelper.type(TypeDecl.new(name: 'CoinType', is_enum: true)))
    assert_equal('*PrivateKey', GoHelper.type(TypeDecl.new(name: 'PrivateKey', is_class: true)))
  end

  def test_argument_and_result_conversions
    data = Parameter.new(name: 'data', type: TypeDecl.new(name: :data))
    pre, expr = GoHelper.argument(data)
    assert_equal('cData', expr)
    assert_equal(['cData := twNewData(data)', 'defer twDeleteData(cData)'], pre)

    key = Parameter.new(name: 'key', type: TypeDecl.new(name: 'PrivateKey', is_class: true))
    pre, expr = GoHelper.argument(key)
    assert_equal('key.ptr', expr)
    assert_equal(['if key.ptr == nil {', "\tpanic(\"walletcore: closed PrivateKey passed as key\")", '}'], pre)

    coin = Parameter.new(name: 'coin', type: TypeDecl.new(name: 'CoinType', is_enum: true))
    assert_equal([[], 'C.enum_TWCoinType(coin)'], GoHelper.argument(coin))

    assert_equal('twDataToBytes(res)', GoHelper.result(TypeDecl.new(name: :data), 'res'))
    assert_equal('newPublicKey(res)', GoHelper.result(TypeDecl.new(name: 'PublicKey', is_class: true), 'res'))
    assert_equal('bool(res)', GoHelper.result(TypeDecl.new(name: :bool), 'res'))
  end

  def test_nullable_class_argument_is_guarded
    wallet = Parameter.new(name: 'wallet', type: TypeDecl.new(name: 'HDWallet', is_class: true, is_nullable: true))
    pre, expr = GoHelper.argument(wallet)
    assert_equal('cWallet', expr)
    assert_include(pre, 'if wallet != nil {')
    assert_include(pre, "\t\tpanic(\"walletcore: closed HDWallet passed as wallet\")")
  end

  def test_comment
    assert_equal("// Hello\n//\n// \\param x value", GoHelper.comment("/// Hello\n///\n/// \\param x value"))
    assert_equal('', GoHelper.comment(''))
    # Lines without the doxygen prefix still become valid Go comments.
    assert_equal("// plain\n// text", GoHelper.comment("plain\n// text"))
  end

  def test_constructor_name
    entity = EntityDecl.new(name: 'PrivateKey', is_struct: false, comment: '')
    ctor = FunctionDecl.new(name: 'CreateWithData', entity: entity, is_method: true,
                            return_type: TypeDecl.new(name: 'PrivateKey', is_class: true), static: true)
    other = FunctionDecl.new(name: 'IsValid', entity: entity, is_method: true,
                             return_type: TypeDecl.new(name: :bool), static: true)
    assert(GoHelper.constructor?(entity, ctor))
    assert(!GoHelper.constructor?(entity, other))
    assert_equal('NewPrivateKeyWithData', GoHelper.constructor_name(entity, ctor))
  end

  def test_enum_values_continue_from_previous
    enum = EnumDecl.new(name: 'Curve', raw_type: TypeDecl.new(name: :uint32), comment: '')
    enum.cases << EnumCaseDecl.new(name: 'A', enum: enum, value: '5', string: nil)
    enum.cases << EnumCaseDecl.new(name: 'B', enum: enum, value: nil, string: nil)
    assert_equal([5, 6], GoHelper.enum_values(enum).map(&:last))
    assert_equal('uint32', GoHelper.enum_type(enum))
  end
end
