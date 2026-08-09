import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

function setupPage({ sync = false, gameClk = 480000, shotClk = 30000 } = {}) {
  resetPage(`
    <div id="gameClkTimer"></div>
    <div id="shotClkTimer"></div>
    <button id="btnRunGameClk"></button>
    <button id="btnRstGameClk"></button>
    <button id="btnEditGameClk"></button>
    <button id="btnRunShotClk"></button>
    <button id="btnRstShotClk"></button>
    <button id="btnEditShotClk"></button>
    <input type="checkbox" id="syncClksCheckbox" />
    <button id="btnHome"></button>
  `);
  globalThis.fetch = vi.fn(() => Promise.resolve());
  document.getElementById('syncClksCheckbox').checked = sync;
  loadScript('src/utils.js');
  loadScript('src/game_clk.js', {
    INITIAL_GAME_CLK_VAL: gameClk,
    GAME_CLK_ENABLE: false,
    RESET_GAME_CLK_VAL: 480000,
  });
  loadScript('src/shot_clk.js', {
    INITIAL_SHOT_CLK_VAL: shotClk,
    SHOT_CLK_ENABLE: false,
    RESET_SHOT_CLK_VAL: 30000,
  });
  loadScript('src/game_and_shot_clk.js', { SYNC_CLKS: sync });
  domReady();
}

describe('game_and_shot_clk.js', () => {
  beforeEach(() => {
    vi.useFakeTimers();
    setupPage();
  });

  afterEach(() => {
    resetPage();
    vi.useRealTimers();
  });

  describe('display refresh', () => {
    it('renders the current values without counting down while stopped', () => {
      vi.advanceTimersByTime(1000);

      expect(document.getElementById('gameClkTimer').textContent).toBe('08:00');
      expect(document.getElementById('shotClkTimer').textContent).toBe('30');
      expect(gameClkCnt).toBe(480000);
      expect(shotClkCnt).toBe(30000);
    });

    it('counts both clocks down by 100 ms per tick while running', () => {
      gameClkEn = true;
      shotClkEn = true;
      vi.advanceTimersByTime(1000);

      expect(gameClkCnt).toBe(479000);
      expect(shotClkCnt).toBe(29000);
      expect(document.getElementById('gameClkTimer').textContent).toBe('07:59');
      expect(document.getElementById('shotClkTimer').textContent).toBe('29');
    });

    it('never counts past zero', () => {
      setupPage({ gameClk: 200, shotClk: 200 });
      gameClkEn = true;
      shotClkEn = true;
      vi.advanceTimersByTime(1000);

      expect(gameClkCnt).toBe(0);
      expect(shotClkCnt).toBe(0);
      expect(document.getElementById('gameClkTimer').textContent).toBe('00:00');
      expect(document.getElementById('shotClkTimer').textContent).toBe('0');
    });

    it('clamps the shot clock to the game clock and auto syncs the clocks', () => {
      setupPage({ gameClk: 10000, shotClk: 30000 });
      shotClkEn = true;
      vi.advanceTimersByTime(100);

      expect(shotClkCnt).toBe(9900);
      expect(document.getElementById('syncClksCheckbox').checked).toBe(true);
      expect(syncGameAndShotClks).toBe(true);
      expect(gameClkEn).toBeTruthy();
      expect(fetch).toHaveBeenCalledWith('/syncClks');
    });
  });

  describe('syncClks', () => {
    it('starts both clocks when one of them is running', () => {
      shotClkEn = true;
      document.getElementById('syncClksCheckbox').checked = true;
      document.getElementById('syncClksCheckbox').dispatchEvent(new Event('change'));

      expect(syncGameAndShotClks).toBe(true);
      expect(gameClkEn).toBeTruthy();
      expect(document.getElementById('btnRunGameClk').textContent).toBe('Stop');
      expect(document.getElementById('btnRunShotClk').textContent).toBe('Stop');
      expect(fetch).toHaveBeenCalledWith('/syncClks');
    });

    it('leaves stopped clocks stopped', () => {
      document.getElementById('syncClksCheckbox').checked = true;
      document.getElementById('syncClksCheckbox').dispatchEvent(new Event('change'));

      expect(gameClkEn).toBeFalsy();
      expect(shotClkEn).toBeFalsy();
      expect(document.getElementById('btnRunGameClk').textContent).toBe('Run');
    });

    it('unsyncs without touching the run state', () => {
      setupPage({ sync: true });
      document.getElementById('syncClksCheckbox').checked = false;
      document.getElementById('syncClksCheckbox').dispatchEvent(new Event('change'));

      expect(syncGameAndShotClks).toBe(false);
      expect(fetch).toHaveBeenCalledWith('/unsyncClks');
    });
  });
});
