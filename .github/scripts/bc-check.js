// Rules for the bc-risk-router workflow, kept out of the YAML so they are unit tested
// (see bc-check.test.js). The workflow supplies the GitHub API lookups.

const MIN_CHARS = 60;

// Persistence-sensitive paths, matched against the PR's changed files. Any match warrants
// a BC audit — the auditor decides what's risky, not these patterns.
const HOT_PATHS = [
  /^src\/Keystore\//,
  /^src\/proto\//,
  /^include\/TrustWalletCore\//,
  /^registry\.json$/,
  /^src\/PrivateKey/,
  /^src\/PublicKey/,
  /^src\/HDWallet/,
  /^swift\/Sources\/KeyStore/,
  /^swift\/Sources\/Wallet\.swift$/,
  /^swift\/Sources\/Watch\.swift$/,
  /^wasm\/src\/keystore\//,
  /(^|\/)Migration/,
  /(^|\/)StoredKey/,
  /(^|\/)backup\//,
  /(^|\/)schema[^/]*\.sql$/,
];

// The token, optionally followed by the full HEAD SHA it attests to.
const TOKEN_REGEX = /\[bc-check:\s*(Pass|Mitigated|Risk-Accepted|N\/A)\]\s*([0-9a-f]{40}(?![0-9a-f]))?/i;
// Pass, Mitigated, and Risk-Accepted all require audit output.
// N/A does not, but is invalid when the audit contains a real risk verdict.
const AUDIT_EVIDENCE_REGEX = /(^|\n)#\s*BC-risk audit\b|(^|\n)\s*Verdict\s*:/i;
const RISK_VERDICT_REGEX = /Verdict\s*[:\-]\s*(RISK|BLOCKER)\b/i;

// `files` is the pulls.listFiles result, which GitHub silently truncates at 3000 entries.
// When it holds fewer files than the PR changes, the unlisted ones may be hot, so the gate
// applies regardless.
function bcScope(files, changedFilesCount) {
  const hotFiles = files
    .flatMap(f => [f.filename, f.previous_filename].filter(Boolean))
    .filter(f => HOT_PATHS.some(re => re.test(f)));
  const truncated = files.length < changedFilesCount;
  return { hotFiles, truncated, applies: truncated || hotFiles.length > 0 };
}

// Text a reader sees: HTML comments removed until none are left (so nesting can't leave a
// new one behind), and an unclosed `<!--` hides everything after it.
function visibleText(body) {
  let prev;
  do {
    prev = body;
    body = body.replace(/<!--[\s\S]*?-->/g, '');
  } while (body !== prev);
  return body.replace(/<!--[\s\S]*$/, '');
}

// Returns why `comment` is not a valid sign-off for `headSha`, or null if it is.
// `editorsOf(comment)` resolves to the login of every edit (the original post included),
// or null when the history can't be read in full. `hasWriteAccess(login)` resolves to a boolean.
async function rejection(comment, { prAuthor, headSha, editorsOf, hasWriteAccess }) {
  const tokenMatch = comment.body.match(TOKEN_REGEX);
  if (!tokenMatch) return 'no [bc-check] token';
  const verdict = tokenMatch[1].toLowerCase();
  const login = comment.user.login;
  if (comment.user.type === 'Bot') return 'posted by a bot';
  if (login === prAuthor) return 'posted by the PR author';
  const stripped = visibleText(comment.body.replace(TOKEN_REGEX, '')).trim();
  if (stripped.length < MIN_CHARS) return `reasoning shorter than ${MIN_CHARS} chars`;
  if (verdict !== 'n/a' && !AUDIT_EVIDENCE_REGEX.test(comment.body)) return 'no audit output';
  if (verdict === 'n/a' && RISK_VERDICT_REGEX.test(comment.body)) return 'N/A used with a RISK/BLOCKER verdict';
  // A sign-off attests to one exact diff, so the token must be followed by the full current
  // HEAD SHA. Timestamps are not used: commit dates are author-controlled, and a sign-off
  // for a later commit must not carry over if the branch is reset to an earlier one.
  // A short prefix is not enough: a commit matching it can be ground out cheaply.
  if (!tokenMatch[2] || tokenMatch[2].toLowerCase() !== headSha.toLowerCase()) {
    return `token is not followed by the full HEAD SHA ${headSha}`;
  }
  // Writers can edit anyone's comment, so every edit must be the poster's own.
  const editors = await editorsOf(comment);
  if (!editors || editors.some(e => e !== login)) return 'edited by someone other than the poster';
  if (!(await hasWriteAccess(login))) return 'commenter has no write access';
  return null;
}

module.exports = { MIN_CHARS, TOKEN_REGEX, bcScope, rejection };
