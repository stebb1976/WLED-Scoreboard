// JavaScript for Water Polo Game Clk Page

let gameClkCnt = INITIAL_GAME_CLK_VAL; // Set the countdown start value in milliseconds
let gameClkEn = GAME_CLK_ENABLE; // Set the initial enable state
let rstGameClkCnt = RESET_GAME_CLK_VAL; // Set the Reset state
const gameTimerElement = document.getElementById('gameClkTimer');

document.addEventListener("DOMContentLoaded", () => {
  bindEvent('btnRunGameClk', 'click', toggleRunGameClk);
  bindEvent('btnRstGameClk', 'click', rstGameClk);
  bindEvent('btnEditGameClk', 'click', editGameClk);
});
    
function toggleRunGameClk() {
  const previousGameClkEn = gameClkEn;
  const previousShotClkEn = typeof shotClkEn === 'undefined' ? undefined : shotClkEn;
  gameClkEn = !gameClkEn;
  setGameClkButtonState();

  if (syncGameAndShotClks) {
    shotClkEn = gameClkEn;
    setShotClkButtonState();
  }

  sendCommand('/toggleRunGameClk').catch(() => { //This handles the LED Matrix update
    //The controller did not accept the command, so show the state it is still in
    gameClkEn = previousGameClkEn;
    setGameClkButtonState();
    if (previousShotClkEn !== undefined) {
      shotClkEn = previousShotClkEn;
      setShotClkButtonState();
    }
  });
}

function rstGameClk() {
  const previousGameClkCnt = gameClkCnt;
  gameClkCnt = rstGameClkCnt;
  sendCommand('/rstGameClk').catch(() => { gameClkCnt = previousGameClkCnt; });
}

function editGameClk() {
  let timeStr = prompt("Enter Game Clock Time in m:ss");
  //Check for a valid format
  if (timeStr !== null) {
    const timeParts = timeStr.split(":");
    if (timeParts.length === 2) {
      const minutes = parseInt(timeParts[0], 10);
      const seconds = parseInt(timeParts[1], 10);
      //The matrix has a single minutes digit, so 9:59 is the largest value
      if (!isNaN(minutes) && !isNaN(seconds) && minutes >= 0 && minutes < 10 && seconds >= 0 && seconds < 60) {
        // Convert to milliseconds and update the countdown
        const totalMilliseconds = (minutes * 60 + seconds) * 1000;
        const previousGameClkCnt = gameClkCnt;
        gameClkCnt = totalMilliseconds;
        sendCommand(`/editGameClk?time=${totalMilliseconds}`).catch(() => { gameClkCnt = previousGameClkCnt; });
      } else {
        alert("Invalid time. Please enter a valid time between 0:00 and 9:59 in m:ss format.");
      }
    } else {
      alert("Invalid format. Please use m::ss format.");
    }
  }
}

function setGameClkButtonState() {
  const btnRunGameClk = getElement('btnRunGameClk');
  if (!btnRunGameClk) return;
  if (gameClkEn) {
    btnRunGameClk.style.backgroundColor = '#c9535a';
    btnRunGameClk.textContent = 'Stop';
  } else {
    btnRunGameClk.style.backgroundColor = '#63de3e';
    btnRunGameClk.textContent = 'Run';
  }
}