// Run with: node --test .github/scripts/bc-check.test.js
const test = require('node:test');
const assert = require('node:assert/strict');
const { bcScope, rejection } = require('./bc-check.js');

const HEAD = 'a'.repeat(32) + '0123abcd';
const AUDIT = '\n\n# BC-risk audit — feature → master\n\nVerdict: SAFE\n\nNo persisted format changes, only new optional proto fields appended.';

const comment = (body, login = 'reviewer', type = 'User') => ({ body, user: { login, type } });
const deps = (overrides = {}) => ({
  prAuthor: 'author',
  headSha: HEAD,
  editorsOf: async c => [c.user.login],
  hasWriteAccess: async () => true,
  ...overrides,
});

test('bcScope matches hot paths, including a rename away from one', () => {
  const files = [{ filename: 'docs/a.md' }, { filename: 'src/Foo.cpp', previous_filename: 'src/Keystore/Foo.cpp' }];
  assert.deepEqual(bcScope(files, 2), { hotFiles: ['src/Keystore/Foo.cpp'], truncated: false, applies: true });
  assert.equal(bcScope([{ filename: 'docs/a.md' }], 1).applies, false);
});

test('bcScope applies when the file list is truncated', () => {
  assert.deepEqual(bcScope([{ filename: 'docs/a.md' }], 3001), { hotFiles: [], truncated: true, applies: true });
});

test('accepts a writer sign-off naming the full HEAD SHA', async () => {
  assert.equal(await rejection(comment(`[bc-check: Pass] ${HEAD}${AUDIT}`), deps()), null);
  assert.equal(await rejection(comment(`[bc-check: N/A]\n${HEAD.toUpperCase()}\n\nOnly a comment typo changed in a keystore file, nothing persisted.`), deps()), null);
});

test('rejects bot, author and non-writer sign-offs', async () => {
  const body = `[bc-check: Pass] ${HEAD}${AUDIT}`;
  assert.equal(await rejection(comment(body, 'github-actions[bot]', 'Bot'), deps()), 'posted by a bot');
  assert.equal(await rejection(comment(body, 'author'), deps()), 'posted by the PR author');
  assert.equal(await rejection(comment(body), deps({ hasWriteAccess: async () => false })), 'commenter has no write access');
});

test('rejects a sign-off edited by anyone but the poster', async () => {
  const c = comment(`[bc-check: Pass] ${HEAD}${AUDIT}`);
  const reason = 'edited by someone other than the poster';
  assert.equal(await rejection(c, deps({ editorsOf: async () => ['reviewer', 'author'] })), reason);
  assert.equal(await rejection(c, deps({ editorsOf: async () => ['reviewer', null] })), reason);
  assert.equal(await rejection(c, deps({ editorsOf: async () => null })), reason);
});

test('rejects a SHA that is short, stale, or not right after the token', async () => {
  const reason = `token is not followed by the full HEAD SHA ${HEAD}`;
  for (const body of [
    `[bc-check: Pass] ${HEAD.slice(0, 12)}${AUDIT}`,
    `[bc-check: Pass] ${'b'.repeat(40)}${AUDIT}`,
    `[bc-check: Pass] ${HEAD}f${AUDIT}`,
    `[bc-check: Pass]${AUDIT} @ ${HEAD}`,
  ]) {
    assert.equal(await rejection(comment(body), deps()), reason, body);
  }
});

test('enforces reasoning length and audit evidence rules', async () => {
  assert.equal(await rejection(comment(`[bc-check: N/A] ${HEAD} too short`), deps()), 'reasoning shorter than 60 chars');
  // Hidden HTML comments don't count, even nested or unclosed.
  const filler = 'hidden filler that would pad the reasoning well past sixty characters';
  for (const hidden of [`<!-- ${filler} -->`, `<!-<!-- -->- ${filler} -->`, `<!-- ${filler}`]) {
    assert.equal(await rejection(comment(`[bc-check: N/A] ${HEAD} short ${hidden}`), deps()), 'reasoning shorter than 60 chars', hidden);
  }
  assert.equal(
    await rejection(comment(`[bc-check: Pass] ${HEAD}\n\nLooked at it carefully and nothing here touches persisted user data.`), deps()),
    'no audit output',
  );
  assert.equal(
    await rejection(comment(`[bc-check: N/A] ${HEAD}${AUDIT.replace('SAFE', 'RISK')}`), deps()),
    'N/A used with a RISK/BLOCKER verdict',
  );
});
