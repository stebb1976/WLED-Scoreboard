// JavaScript for Water Polo Game Clk Page

let gameClkCnt = INITIAL_GAME_CLK_VAL; // Set the countdown start value in milliseconds
let gameClkEn = GAME_CLK_ENABLE; // Set the initial enable state
let rstGameClkCnt = RESET_GAME_CLK_VAL; // Set the Reset state
const gameTimerElement = document.getElementById('gameClkTimer');

document.addEventListener("DOMContentLoaded", () => {
  document.getElementById('btnRunGameClk').addEventListener('click', toggleRunGameClk);
  document.getElementById('btnRstGameClk').addEventListener('click', rstGameClk);
  document.getElementById('btnEditGameClk').addEventListener('click', editGameClk);
});
    
function toggleRunGameClk() {
  gameClkEn = !gameClkEn;
  setGameClkButtonState();
  fetch('/toggleRunGameClk'); //This handles the LED Matrix update

  if (syncGameAndShotClks) {
    shotClkEn = gameClkEn;
    setShotClkButtonState();
  }
}

function rstGameClk() {
  gameClkCnt = rstGameClkCnt;
  fetch('/rstGameClk');
}

function editGameClk() {
  const totalMilliseconds = promptMinutesSecondsAsMillis("Enter Game Clock Time in m:ss");
  if (totalMilliseconds === null) return;
  gameClkCnt = totalMilliseconds;
  fetch(`/editGameClk?time=${totalMilliseconds}`);
}

function setGameClkButtonState() {
  setRunStopButtonState('btnRunGameClk', gameClkEn);
}