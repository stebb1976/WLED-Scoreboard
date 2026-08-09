// JavaScript for Water Polo Game Clk Page

//Create internal timers to update the display
const interval = setInterval(() => {
  // Shot Clock Timer
  shotClkCnt = tickCountdownMillis(shotClkCnt, shotClkEn);
  shotClkTimerElement.textContent = Math.round(shotClkCnt/1000); // Update the timer display
}, CLK_TICK_MILLIS);

document.addEventListener("DOMContentLoaded", initHomeButton);