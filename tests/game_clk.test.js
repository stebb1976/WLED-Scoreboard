import { describe, it, expect, beforeEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

function setupPage({ enabled = false, sync = false } = {}) {
  resetPage(`
    <div id="gameClkTimer"></div>
    <button id="btnRunGameClk"></button>
    <button id="btnRstGameClk"></button>
    <button id="btnEditGameClk"></button>
  `);
  globalThis.fetch = vi.fn(() => Promise.resolve());
  globalThis.alert = vi.fn();
  globalThis.prompt = vi.fn();
  // Provided by game_and_shot_clk.js / shot_clk.js on the combined page.
  globalThis.syncGameAndShotClks = sync;
  globalThis.shotClkEn = false;
  globalThis.setShotClkButtonState = vi.fn();
  loadScript('src/game_clk.js', {
    INITIAL_GAME_CLK_VAL: 480000,
    GAME_CLK_ENABLE: enabled,
    RESET_GAME_CLK_VAL: 480000,
  });
  domReady();
}

describe('game_clk.js', () => {
  beforeEach(() => {
    setupPage();
  });

  describe('toggleRunGameClk', () => {
    it('starts the clock and shows the stop label', () => {
      document.getElementById('btnRunGameClk').click();

      expect(gameClkEn).toBe(true);
      expect(document.getElementById('btnRunGameClk').textContent).toBe('Stop');
      expect(fetch).toHaveBeenCalledWith('/toggleRunGameClk');
    });

    it('stops the clock and shows the run label', () => {
      setupPage({ enabled: true });
      document.getElementById('btnRunGameClk').click();

      expect(gameClkEn).toBe(false);
      expect(document.getElementById('btnRunGameClk').textContent).toBe('Run');
    });

    it('leaves the shot clock alone when the clocks are not synced', () => {
      document.getElementById('btnRunGameClk').click();

      expect(shotClkEn).toBe(false);
      expect(setShotClkButtonState).not.toHaveBeenCalled();
    });

    it('drives the shot clock when the clocks are synced', () => {
      setupPage({ sync: true });
      document.getElementById('btnRunGameClk').click();

      expect(shotClkEn).toBe(true);
      expect(setShotClkButtonState).toHaveBeenCalled();
    });
  });

  describe('rstGameClk', () => {
    it('restores the reset value', () => {
      gameClkCnt = 1234;
      document.getElementById('btnRstGameClk').click();

      expect(gameClkCnt).toBe(480000);
      expect(fetch).toHaveBeenCalledWith('/rstGameClk');
    });
  });

  describe('editGameClk', () => {
    it('converts m:ss input to milliseconds', () => {
      prompt.mockReturnValue('7:30');
      document.getElementById('btnEditGameClk').click();

      expect(gameClkCnt).toBe(450000);
      expect(fetch).toHaveBeenCalledWith('/editGameClk?time=450000');
    });

    it('keeps the current value when the prompt is cancelled', () => {
      prompt.mockReturnValue(null);
      document.getElementById('btnEditGameClk').click();

      expect(gameClkCnt).toBe(480000);
      expect(fetch).not.toHaveBeenCalled();
      expect(alert).not.toHaveBeenCalled();
    });

    it.each(['8', '8:30:00', ''])('rejects %o as a malformed time', (input) => {
      prompt.mockReturnValue(input);
      document.getElementById('btnEditGameClk').click();

      expect(gameClkCnt).toBe(480000);
      expect(fetch).not.toHaveBeenCalled();
      expect(alert).toHaveBeenCalledWith('Invalid format. Please use m::ss format.');
    });

    it.each(['-1:00', '8:60', 'a:b'])('rejects %o as an out of range time', (input) => {
      prompt.mockReturnValue(input);
      document.getElementById('btnEditGameClk').click();

      expect(gameClkCnt).toBe(480000);
      expect(fetch).not.toHaveBeenCalled();
      expect(alert).toHaveBeenCalledWith(
        'Invalid time. Please enter a valid time in m::ss format.',
      );
    });
  });
});
