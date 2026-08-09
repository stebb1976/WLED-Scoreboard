import { describe, it, expect, beforeEach } from 'vitest';
import { loadScript } from './helpers/loadScript.js';

describe.each(['src/utils.js', 'data/utils.js'])('%s', (scriptPath) => {
  beforeEach(() => {
    loadScript(scriptPath);
  });

  describe('formatTime', () => {
    it('zero pads minutes and seconds', () => {
      expect(formatTime(0)).toBe('00:00');
      expect(formatTime(5)).toBe('00:05');
      expect(formatTime(65)).toBe('01:05');
    });

    it('does not wrap minutes at 60', () => {
      expect(formatTime(3600)).toBe('60:00');
      expect(formatTime(3661)).toBe('61:01');
    });
  });

  describe('isNumber', () => {
    it('accepts numeric strings', () => {
      expect(isNumber('0')).toBe(true);
      expect(isNumber('42')).toBe(true);
      expect(isNumber('-3.5')).toBe(true);
      expect(isNumber(' 7 ')).toBe(true);
    });

    it('rejects empty, blank and non numeric strings', () => {
      expect(isNumber('')).toBe(false);
      expect(isNumber('   ')).toBe(false);
      expect(isNumber('abc')).toBe(false);
      expect(isNumber('12abc')).toBe(false);
    });
  });
});
