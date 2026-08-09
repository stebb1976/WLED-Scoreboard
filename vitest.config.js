import { defineConfig } from 'vitest/config';

export default defineConfig({
  test: {
    environment: 'jsdom',
    include: ['tests/**/*.test.js'],
    restoreMocks: true,
    coverage: {
      provider: 'v8',
      include: ['src/**/*.js', 'data/**/*.js'],
      exclude: ['src/scripts copy.js'],
      reporter: ['text', 'html'],
    },
  },
});
