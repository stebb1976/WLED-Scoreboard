import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

describe('game_clk_only.js', () => {
  function setupPage(gameClk) {
    resetPage(`
      <div id="gameClkTimer"></div>
      <button id="btnRunGameClk"></button>
      <button id="btnRstGameClk"></button>
      <button id="btnEditGameClk"></button>
      <button id="btnHome"></button>
    `);
    globalThis.fetch = vi.fn(() => Promise.resolve());
    globalThis.syncGameAndShotClks = false;
    loadScript('src/utils.js');
    loadScript('src/game_clk.js', {
      INITIAL_GAME_CLK_VAL: gameClk,
      GAME_CLK_ENABLE: false,
      RESET_GAME_CLK_VAL: 480000,
    });
    loadScript('src/game_clk_only.js');
    domReady();
  }

  beforeEach(() => {
    vi.useFakeTimers();
    setupPage(480000);
  });

  afterEach(() => {
    resetPage();
    vi.useRealTimers();
  });

  it('refreshes the display without counting down while stopped', () => {
    vi.advanceTimersByTime(500);

    expect(gameClkCnt).toBe(480000);
    expect(document.getElementById('gameClkTimer').textContent).toBe('08:00');
  });

  it('counts down by 100 ms per tick while running', () => {
    gameClkEn = true;
    vi.advanceTimersByTime(1500);

    expect(gameClkCnt).toBe(478500);
    expect(document.getElementById('gameClkTimer').textContent).toBe('07:59');
  });

  it('stops at zero', () => {
    setupPage(150);
    gameClkEn = true;
    vi.advanceTimersByTime(1000);

    expect(gameClkCnt).toBe(0);
    expect(document.getElementById('gameClkTimer').textContent).toBe('00:00');
  });
});

describe('shot_clk_only.js', () => {
  function setupPage(shotClk) {
    resetPage(`
      <div id="shotClkTimer"></div>
      <button id="btnRunShotClk"></button>
      <button id="btnRstShotClk"></button>
      <button id="btnEditShotClk"></button>
      <button id="btnHome"></button>
    `);
    globalThis.fetch = vi.fn(() => Promise.resolve());
    globalThis.syncGameAndShotClks = false;
    loadScript('src/utils.js');
    loadScript('src/shot_clk.js', {
      INITIAL_SHOT_CLK_VAL: shotClk,
      SHOT_CLK_ENABLE: false,
      RESET_SHOT_CLK_VAL: 30000,
    });
    loadScript('src/shot_clk_only.js');
    domReady();
  }

  beforeEach(() => {
    vi.useFakeTimers();
    setupPage(30000);
  });

  afterEach(() => {
    resetPage();
    vi.useRealTimers();
  });

  it('refreshes the display without counting down while stopped', () => {
    vi.advanceTimersByTime(500);

    expect(shotClkCnt).toBe(30000);
    expect(document.getElementById('shotClkTimer').textContent).toBe('30');
  });

  it('counts down by 100 ms per tick while running', () => {
    shotClkEn = true;
    vi.advanceTimersByTime(1000);

    expect(shotClkCnt).toBe(29000);
    expect(document.getElementById('shotClkTimer').textContent).toBe('29');
  });

  it('stops at zero', () => {
    setupPage(150);
    shotClkEn = true;
    vi.advanceTimersByTime(1000);

    expect(shotClkCnt).toBe(0);
    expect(document.getElementById('shotClkTimer').textContent).toBe('0');
  });
});
