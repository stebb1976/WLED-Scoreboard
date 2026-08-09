// JavaScript for Water Polo Scoreboard Utilities Functions

const CLK_TICK_MILLIS = 100; // Display refresh/decrement interval used by every clock page
const RUN_BUTTON_COLOR = '#63de3e';
const STOP_BUTTON_COLOR = '#c9535a';

function formatTime(seconds) {
  const minutes = Math.floor(seconds / 60);
  const remainingSeconds = seconds % 60;
  return String(minutes).padStart(2, '0') + ":" + String(remainingSeconds).padStart(2, '0');
}

function isNumber(str) {
    return !isNaN(str) && str.trim() !== ""; // Ensure it's not empty or whitespace
}

// Show "Stop" while a clock is running and "Run" while it is stopped.
function setRunStopButtonState(buttonId, running) {
  const button = document.getElementById(buttonId);
  if (!button) return;
  button.style.backgroundColor = running ? STOP_BUTTON_COLOR : RUN_BUTTON_COLOR;
  button.textContent = running ? 'Stop' : 'Run';
}

function initHomeButton() {
  document.getElementById('btnHome').addEventListener('click', () => { location.href = './'; });
}

// Advance a millisecond countdown by one tick, clamped at zero.
function tickCountdownMillis(millis, running, step) {
  if (!running) return millis;
  const remaining = millis - (step === undefined ? CLK_TICK_MILLIS : step);
  return remaining < 0 ? 0 : remaining;
}

// Prompt for a "ss" time. Returns the value in milliseconds, or null if cancelled/invalid.
function promptSecondsAsMillis(message) {
  const timeStr = prompt(message);
  if (timeStr === null) return null;
  const seconds = parseInt(timeStr, 10);
  if (isNaN(seconds) || seconds < 0) {
    alert("Invalid time. Please enter a valid time in ss format.");
    return null;
  }
  return seconds * 1000;
}

// Prompt for a "m:ss" time. Returns the value in milliseconds, or null if cancelled/invalid.
function promptMinutesSecondsAsMillis(message) {
  const timeStr = prompt(message);
  if (timeStr === null) return null;
  const timeParts = timeStr.split(":");
  if (timeParts.length !== 2) {
    alert("Invalid format. Please use m::ss format.");
    return null;
  }
  const minutes = parseInt(timeParts[0], 10);
  const seconds = parseInt(timeParts[1], 10);
  if (isNaN(minutes) || isNaN(seconds) || minutes < 0 || seconds < 0 || seconds >= 60) {
    alert("Invalid time. Please enter a valid time in m::ss format.");
    return null;
  }
  return (minutes * 60 + seconds) * 1000;
}
