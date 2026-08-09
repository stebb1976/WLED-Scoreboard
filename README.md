# WLED-Scoreboard
Water Polo Scoreboard using a WLED Controller

## Tests

The browser scripts served by the firmware (`src/*.js`, `data/*.js`) are covered by
[Vitest](https://vitest.dev/) running in a jsdom page, and the PlatformIO pre-build script
(`src/embed_scripts.py`) is covered by `unittest`.

```sh
npm install
npm test              # JavaScript tests
npm run coverage      # JavaScript tests with a coverage report
npm run test:python   # embed_scripts.py tests
```
