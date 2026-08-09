import { describe, it, expect, beforeEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

function setupPage({ enabled = false, sync = false, gameClkCnt } = {}) {
  resetPage(`
    <div id="shotClkTimer"></div>
    <button id="btnRunShotClk"></button>
    <button id="btnRstShotClk"></button>
    <button id="btnEditShotClk"></button>
  `);
  globalThis.fetch = vi.fn(() => Promise.resolve());
  globalThis.alert = vi.fn();
  globalThis.prompt = vi.fn();
  // Provided by game_and_shot_clk.js / game_clk.js on the combined page.
  globalThis.syncGameAndShotClks = sync;
  globalThis.gameClkEn = false;
  globalThis.setGameClkButtonState = vi.fn();
  if (gameClkCnt === undefined) delete globalThis.gameClkCnt;
  else globalThis.gameClkCnt = gameClkCnt;
  loadScript('src/shot_clk.js', {
    INITIAL_SHOT_CLK_VAL: 30000,
    SHOT_CLK_ENABLE: enabled,
    RESET_SHOT_CLK_VAL: 30000,
  });
  domReady();
}

describe('shot_clk.js', () => {
  beforeEach(() => {
    setupPage();
  });

  describe('toggleRunShotClk', () => {
    it('starts the clock and shows the stop label', () => {
      document.getElementById('btnRunShotClk').click();

      expect(shotClkEn).toBe(true);
      expect(document.getElementById('btnRunShotClk').textContent).toBe('Stop');
      expect(fetch).toHaveBeenCalledWith('/toggleRunShotClk');
    });

    it('stops the clock and shows the run label', () => {
      setupPage({ enabled: true });
      document.getElementById('btnRunShotClk').click();

      expect(shotClkEn).toBe(false);
      expect(document.getElementById('btnRunShotClk').textContent).toBe('Run');
    });

    it('drives the game clock only when the clocks are synced', () => {
      document.getElementById('btnRunShotClk').click();
      expect(gameClkEn).toBe(false);

      setupPage({ sync: true });
      document.getElementById('btnRunShotClk').click();
      expect(gameClkEn).toBe(true);
      expect(setGameClkButtonState).toHaveBeenCalled();
    });
  });

  describe('rstShotClk', () => {
    it('restores the reset value when there is no game clock', () => {
      shotClkCnt = 1000;
      document.getElementById('btnRstShotClk').click();

      expect(shotClkCnt).toBe(30000);
      expect(fetch).toHaveBeenCalledWith('/rstShotClk');
    });

    it('restores the reset value when the game clock has more time left', () => {
      setupPage({ gameClkCnt: 60000 });
      shotClkCnt = 1000;
      document.getElementById('btnRstShotClk').click();

      expect(shotClkCnt).toBe(30000);
    });

    it('clamps to the game clock when the game clock has less time left', () => {
      setupPage({ gameClkCnt: 12000 });
      shotClkCnt = 1000;
      document.getElementById('btnRstShotClk').click();

      expect(shotClkCnt).toBe(12000);
    });
  });

  describe('editShotClk', () => {
    it('converts a seconds input to milliseconds', () => {
      prompt.mockReturnValue('20');
      document.getElementById('btnEditShotClk').click();

      expect(shotClkCnt).toBe(20000);
      expect(fetch).toHaveBeenCalledWith('/editShotClk?time=20000');
    });

    it('keeps the current value when the prompt is cancelled', () => {
      prompt.mockReturnValue(null);
      document.getElementById('btnEditShotClk').click();

      expect(shotClkCnt).toBe(30000);
      expect(fetch).not.toHaveBeenCalled();
    });

    it.each(['-5', 'abc', ''])('rejects %o', (input) => {
      prompt.mockReturnValue(input);
      document.getElementById('btnEditShotClk').click();

      expect(shotClkCnt).toBe(30000);
      expect(fetch).not.toHaveBeenCalled();
      expect(alert).toHaveBeenCalledWith('Invalid time. Please enter a valid time in ss format.');
    });
  });
});
