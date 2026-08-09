// JavaScript for Water Polo Scoreboard Game & Shot Clk Page

let syncGameAndShotClks = SYNC_CLKS; // Set the initial sync state 

//Create internal timers to update the display
const interval = setInterval(() => {
  // Game Clock Timer
  gameClkCnt = tickCountdownMillis(gameClkCnt, gameClkEn);
  gameTimerElement.textContent = formatTime(Math.round(gameClkCnt/1000)); // Update the timer display

  // Shot Clock Timer
  if(shotClkEn) {
    //If the shot clock is greater than the game clock then make them equal
    if(shotClkCnt > gameClkCnt) {
      shotClkCnt = gameClkCnt;
      //Automatically sync the start/stop for the game and shot clk when the game clk & shot clk are the same
      document.getElementById("syncClksCheckbox").checked = true;
      syncClks();    
    }
  }
  shotClkCnt = tickCountdownMillis(shotClkCnt, shotClkEn);
  shotClkTimerElement.textContent = Math.round(shotClkCnt/1000); // Update the timer display
  
}, CLK_TICK_MILLIS);

document.addEventListener("DOMContentLoaded", () => {
  initHomeButton();
  document.getElementById("syncClksCheckbox").addEventListener("change", syncClks);
});

function syncClks() {
  syncGameAndShotClks = document.getElementById("syncClksCheckbox").checked;
  if(syncGameAndShotClks) {
    //If either clock is running, make them both run
    gameClkEn = shotClkEn | gameClkEn;
    shotClkEn = shotClkEn | gameClkEn;
    setGameClkButtonState();
    setShotClkButtonState();
  }
  fetch(syncGameAndShotClks ? '/syncClks' : '/unsyncClks');
}


