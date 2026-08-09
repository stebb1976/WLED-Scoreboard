import { describe, it, expect, beforeEach, afterEach, vi } from 'vitest';
import { loadScript, domReady, resetPage } from './helpers/loadScript.js';

function setupPage({ countdown = false, rolloverSeconds = 60, intervals = 3 } = {}) {
  const intervalRows = Array.from(
    { length: intervals },
    (_, i) => `
      <div class="interval-row">
        <input type="text" value="Interval ${i + 1}" class="label-input" />
        <input type="number" value="45" min="1" class="time-input" />
        <button onclick="removeInterval(this)">Remove</button>
      </div>`,
  ).join('');
  resetPage(`
    <div id="paceClkTimer"></div>
    <button id="btnHome"></button>
    <button id="btnRunPaceClk"></button>
    <button id="btnRstPaceClk"></button>
    <button id="btnEditPaceClk"></button>
    <input type="checkbox" id="checkboxPaceCountdown" />
    <input type="number" id="txtboxRolloverVal" value="${rolloverSeconds}" />
    <div id="intervals">${intervalRows}</div>
    <button onclick="startSequence()">Start</button>
  `);
  globalThis.fetch = vi.fn(() => Promise.resolve());
  globalThis.alert = vi.fn();
  globalThis.prompt = vi.fn();
  document.getElementById('checkboxPaceCountdown').checked = countdown;
  loadScript('data/pace_clk.js');
  // Inline onclick attributes resolve against the jsdom window, which does not
  // see the functions evaluated by the test harness; the tests call them
  // directly instead.
  document.querySelectorAll('[onclick]').forEach((el) => {
    el.onclick = null;
  });
  domReady();
  setPaceRolloverVal();
  fetch.mockClear();
}

describe('pace_clk.js', () => {
  beforeEach(() => {
    vi.useFakeTimers();
    setupPage();
  });

  afterEach(() => {
    resetPage();
    vi.useRealTimers();
  });

  describe('getPaceCountdown', () => {
    it('reports the countdown direction to the firmware on change', () => {
      document.getElementById('checkboxPaceCountdown').checked = true;
      document.getElementById('checkboxPaceCountdown').dispatchEvent(new Event('change'));

      expect(paceCountdown).toBe(true);
      expect(fetch).toHaveBeenCalledWith('/togglePaceCountdown?paceCountdown=true');
    });
  });

  describe('setPaceRolloverVal', () => {
    it('converts the rollover input from seconds to milliseconds', () => {
      document.getElementById('txtboxRolloverVal').value = '15';
      document.getElementById('txtboxRolloverVal').dispatchEvent(new Event('change'));

      expect(paceClkRolloverMilliSecCnt).toBe(15000);
      expect(fetch).toHaveBeenCalledWith('/setPaceRolloverVal?paceClkRolloverCnt=15');
    });
  });

  describe('display refresh', () => {
    it('counts up while running and rolls over at the rollover value', () => {
      setupPage({ rolloverSeconds: 2 });
      vi.advanceTimersByTime(1000);

      expect(paceClkCnt).toBe(1);
      expect(document.getElementById('paceClkTimer').textContent).toBe('1');

      vi.advanceTimersByTime(1000);

      expect(paceClkCnt).toBe(0);
      expect(paceClkMilliSecCnt).toBe(0);
    });

    it('counts down while running and rolls over at zero', () => {
      setupPage({ countdown: true, rolloverSeconds: 2 });
      paceClkMilliSecCnt = 2000;
      vi.advanceTimersByTime(1000);

      expect(paceClkCnt).toBe(1);

      vi.advanceTimersByTime(1000);

      expect(paceClkMilliSecCnt).toBe(2000);
      expect(paceClkCnt).toBe(2);
    });

    it('holds the value while stopped', () => {
      document.getElementById('btnRunPaceClk').click();
      vi.advanceTimersByTime(1000);

      expect(paceClkEn).toBe(false);
      expect(paceClkMilliSecCnt).toBe(0);
    });
  });

  describe('toggleRunPaceClk', () => {
    it('toggles the run state and the button label', () => {
      document.getElementById('btnRunPaceClk').click();

      expect(paceClkEn).toBe(false);
      expect(document.getElementById('btnRunPaceClk').textContent).toBe('Run');
      expect(fetch).toHaveBeenCalledWith('/toggleRunPaceClk');

      document.getElementById('btnRunPaceClk').click();

      expect(paceClkEn).toBe(true);
      expect(document.getElementById('btnRunPaceClk').textContent).toBe('Stop');
    });
  });

  describe('rstPaceClk', () => {
    it('resets to zero when counting up', () => {
      paceClkMilliSecCnt = 4000;
      document.getElementById('btnRstPaceClk').click();

      expect(paceClkMilliSecCnt).toBe(0);
      expect(fetch).toHaveBeenCalledWith('/rstPaceClk');
    });

    it('resets to the rollover value when counting down', () => {
      setupPage({ countdown: true, rolloverSeconds: 30 });
      paceClkMilliSecCnt = 4000;
      document.getElementById('btnRstPaceClk').click();

      expect(paceClkMilliSecCnt).toBe(30000);
    });
  });

  describe('editPaceClk', () => {
    it('converts a seconds input to milliseconds', () => {
      prompt.mockReturnValue('45');
      document.getElementById('btnEditPaceClk').click();

      expect(paceClkMilliSecCnt).toBe(45000);
      expect(fetch).toHaveBeenCalledWith('/editPaceClk?time=45000');
    });

    it('keeps the current value when the prompt is cancelled', () => {
      prompt.mockReturnValue(null);
      document.getElementById('btnEditPaceClk').click();

      expect(paceClkMilliSecCnt).toBe(0);
      expect(fetch).not.toHaveBeenCalled();
    });

    it.each(['-1', 'abc'])('rejects %o', (input) => {
      prompt.mockReturnValue(input);
      document.getElementById('btnEditPaceClk').click();

      expect(paceClkMilliSecCnt).toBe(0);
      expect(alert).toHaveBeenCalledWith('Invalid time. Please enter a valid time in ss format.');
    });
  });

  describe('interval list', () => {
    it('appends a numbered interval row', () => {
      addInterval();

      const rows = document.querySelectorAll('.interval-row');
      expect(rows).toHaveLength(4);
      expect(rows[3].querySelector('.label-input').value).toBe('Interval 4');
      expect(rows[3].querySelector('.time-input').value).toBe('45');
    });

    it('removes the row owning the clicked button', () => {
      const rows = document.querySelectorAll('.interval-row');
      removeInterval(rows[1].querySelector('button'));

      const remaining = [...document.querySelectorAll('.interval-row')].map(
        (row) => row.querySelector('.label-input').value,
      );
      expect(remaining).toEqual(['Interval 1', 'Interval 3']);
    });

    it('highlights only the selected interval', () => {
      highlightInterval(1);

      const active = [...document.querySelectorAll('.interval-row')].map((row) =>
        row.classList.contains('active'),
      );
      expect(active).toEqual([false, true, false]);
    });

    it('highlights the first interval when a sequence starts and clears it on reset', () => {
      startSequence();
      expect(document.querySelectorAll('.interval-row')[0].classList.contains('active')).toBe(true);
      expect(currentIndex).toBe(0);

      resetSequence();
      expect(document.querySelectorAll('.active')).toHaveLength(0);
    });

    it('advances through the intervals and wraps around', () => {
      startSequence();
      nextInterval();
      expect(currentIndex).toBe(1);

      nextInterval();
      nextInterval();
      expect(currentIndex).toBe(0);
      expect(document.querySelectorAll('.interval-row')[0].classList.contains('active')).toBe(true);
    });
  });

  describe('interval sequence runner', () => {
    it('counts each interval down in the pace clock display and clears the highlight', async () => {
      setupPage({ intervals: 2 });
      document.querySelectorAll('.time-input')[0].value = '1';
      document.querySelectorAll('.time-input')[1].value = '1';

      document.querySelector('button[onclick="startSequence()"]').click();
      expect(document.getElementById('paceClkTimer').textContent).toBe('00:01');

      await vi.advanceTimersByTimeAsync(1000);
      expect(document.querySelectorAll('.interval-row')[1].classList.contains('active')).toBe(true);

      await vi.advanceTimersByTimeAsync(1000);
      expect(document.querySelectorAll('.active')).toHaveLength(0);
    });
  });
});
