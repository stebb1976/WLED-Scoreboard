import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { vi } from 'vitest';

const repoRoot = path.resolve(fileURLToPath(import.meta.url), '..', '..', '..');

/**
 * The browser scripts of this project are plain classic scripts that rely on
 * globals shared between files (they are concatenated into a page by the
 * firmware). Top level `let`/`const` bindings would live in the global lexical
 * scope, which is not reachable through `globalThis` from the test file, so
 * they are rewritten to `var` before evaluation.
 */
function toGlobalDeclarations(source) {
  return source.replace(/^(let|const)\s+/gm, 'var ');
}

// The scripts register DOMContentLoaded listeners at load time, which have to
// be dropped when a page is torn down between tests.
const domReadyListeners = [];

const nativeAddEventListener = document.addEventListener.bind(document);
document.addEventListener = (type, listener, options) => {
  if (type === 'DOMContentLoaded') domReadyListeners.push(listener);
  nativeAddEventListener(type, listener, options);
};

/** Tears down the previous page and installs `html` as the new document body. */
export function resetPage(html = '') {
  while (domReadyListeners.length) {
    document.removeEventListener('DOMContentLoaded', domReadyListeners.pop());
  }
  if (vi.isFakeTimers()) vi.clearAllTimers();
  document.body.innerHTML = html;
}

/**
 * Evaluates a project script in the current (jsdom) global context.
 *
 * @param {string} relativePath script path relative to the repository root
 * @param {Record<string, unknown>} [globals] globals the script expects to
 *   already exist, e.g. the constants injected by the firmware
 */
export function loadScript(relativePath, globals = {}) {
  for (const [name, value] of Object.entries(globals)) {
    globalThis[name] = value;
  }
  const absolutePath = path.join(repoRoot, relativePath);
  const source = fs.readFileSync(absolutePath, 'utf8');
  vm.runInThisContext(toGlobalDeclarations(source), {
    filename: pathToFileURL(absolutePath).href,
  });
}

/** Fires DOMContentLoaded so scripts wire up their event listeners. */
export function domReady() {
  document.dispatchEvent(new window.Event('DOMContentLoaded'));
}
