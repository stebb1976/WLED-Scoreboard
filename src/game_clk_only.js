// JavaScript for Water Polo Game Clk Page

//Create internal timers to update the display
const interval = setInterval(() => {
  // Game Clock Timer
  gameClkCnt = tickCountdownMillis(gameClkCnt, gameClkEn);
  gameTimerElement.textContent = formatTime(Math.round(gameClkCnt/1000)); // Update the timer display
}, CLK_TICK_MILLIS);

document.addEventListener("DOMContentLoaded", initHomeButton);