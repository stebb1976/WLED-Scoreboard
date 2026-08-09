// JavaScript for Water Polo Shot Clk Page


let shotClkCnt = INITIAL_SHOT_CLK_VAL; // Set the countdown start value in seconds
let shotClkEn = SHOT_CLK_ENABLE; // Set the initial enable state
let rstShotClkCnt = RESET_SHOT_CLK_VAL; // Set the Reset state
const shotClkTimerElement = document.getElementById('shotClkTimer');

document.addEventListener("DOMContentLoaded", () => {
  document.getElementById('btnRunShotClk').addEventListener('click', toggleRunShotClk);
  document.getElementById('btnRstShotClk').addEventListener('click', rstShotClk);
  document.getElementById('btnEditShotClk').addEventListener('click', editShotClk);
});

function toggleRunShotClk() {
  shotClkEn = !shotClkEn; 
  setShotClkButtonState();
  fetch('/toggleRunShotClk');

  if (syncGameAndShotClks) {
    gameClkEn = shotClkEn;
    setGameClkButtonState();
  }
}

function rstShotClk() {
  //If the shot clock is greater than the game clock then make them equal
  if (typeof gameClkCnt === 'undefined') {
    shotClkCnt = rstShotClkCnt;
  } else {
    if(rstShotClkCnt > gameClkCnt) shotClkCnt = gameClkCnt;
    else shotClkCnt = rstShotClkCnt;
  }
  fetch('/rstShotClk');
}

function editShotClk() {
  const totalMilliseconds = promptSecondsAsMillis("Enter Shot Clock Time in seconds");
  if (totalMilliseconds === null) return;
  shotClkCnt = totalMilliseconds;
  fetch(`/editShotClk?time=${totalMilliseconds}`);
}

function setShotClkButtonState() {
  setRunStopButtonState('btnRunShotClk', shotClkEn);
}