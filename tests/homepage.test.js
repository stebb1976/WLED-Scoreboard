import { describe, it, expect, beforeEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

function setupPage(initialDisplayOn) {
  resetPage('<button id="btnLEDToggle"></button>');
  globalThis.fetch = vi.fn(() => Promise.resolve());
  loadScript('src/homepage.js', {
    INITIAL_DISPLAY_ON_STATE: initialDisplayOn,
  });
  domReady();
}

describe('homepage.js', () => {
  beforeEach(() => {
    setupPage(true);
  });

  it('renders the "on" state when the display starts on', () => {
    setDisplayOnButtonState();
    const btn = document.getElementById('btnLEDToggle');
    expect(btn.textContent).toBe('Display On');
    expect(btn.style.backgroundColor).toBe('rgb(99, 222, 62)');
  });

  it('renders the "off" state when the display starts off', () => {
    setupPage(false);
    setDisplayOnButtonState();
    const btn = document.getElementById('btnLEDToggle');
    expect(btn.textContent).toBe('Display Off');
    expect(btn.style.backgroundColor).toBe('rgb(201, 83, 90)');
  });

  it('toggles the state and notifies the firmware on click', () => {
    document.getElementById('btnLEDToggle').click();

    expect(displayOn).toBe(false);
    expect(document.getElementById('btnLEDToggle').textContent).toBe('Display Off');
    expect(fetch).toHaveBeenCalledWith('/toggleDisplayOn');

    document.getElementById('btnLEDToggle').click();

    expect(displayOn).toBe(true);
    expect(document.getElementById('btnLEDToggle').textContent).toBe('Display On');
    expect(fetch).toHaveBeenCalledTimes(2);
  });
});
