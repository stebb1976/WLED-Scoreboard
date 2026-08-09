// JavaScript for Water Polo Shot Clk Page


let shotClkCnt = INITIAL_SHOT_CLK_VAL; // Set the countdown start value in seconds
let shotClkEn = SHOT_CLK_ENABLE; // Set the initial enable state
let rstShotClkCnt = RESET_SHOT_CLK_VAL; // Set the Reset state
const shotClkTimerElement = document.getElementById('shotClkTimer');

document.addEventListener("DOMContentLoaded", () => {
  bindEvent('btnRunShotClk', 'click', toggleRunShotClk);
  bindEvent('btnRstShotClk', 'click', rstShotClk);
  bindEvent('btnEditShotClk', 'click', editShotClk);
});

function toggleRunShotClk() {
  const previousShotClkEn = shotClkEn;
  const previousGameClkEn = typeof gameClkEn === 'undefined' ? undefined : gameClkEn;
  shotClkEn = !shotClkEn; 
  setShotClkButtonState();

  if (syncGameAndShotClks) {
    gameClkEn = shotClkEn;
    setGameClkButtonState();
  }

  sendCommand('/toggleRunShotClk').catch(() => {
    //The controller did not accept the command, so show the state it is still in
    shotClkEn = previousShotClkEn;
    setShotClkButtonState();
    if (previousGameClkEn !== undefined) {
      gameClkEn = previousGameClkEn;
      setGameClkButtonState();
    }
  });
}

function rstShotClk() {
  const previousShotClkCnt = shotClkCnt;
  //If the shot clock is greater than the game clock then make them equal
  if (typeof gameClkCnt === 'undefined') {
    shotClkCnt = rstShotClkCnt;
  } else {
    if(rstShotClkCnt > gameClkCnt) shotClkCnt = gameClkCnt;
    else shotClkCnt = rstShotClkCnt;
  }
  sendCommand('/rstShotClk').catch(() => { shotClkCnt = previousShotClkCnt; });
}

function editShotClk() {
  let timeStr = prompt("Enter Shot Clock Time in seconds");
  //Check for a valid format
  if (timeStr !== null) {
    const seconds = parseInt(timeStr, 10);
    //The matrix has two shot clock digits, so 99 seconds is the largest value
    if (!isNaN(seconds) && seconds >= 0 && seconds <= 99) {
      // Convert to milliseconds and update the countdown
      const totalMilliseconds = seconds * 1000;
      const previousShotClkCnt = shotClkCnt;
      shotClkCnt = totalMilliseconds;
      sendCommand(`/editShotClk?time=${totalMilliseconds}`).catch(() => { shotClkCnt = previousShotClkCnt; });
    } else {
      alert("Invalid time. Please enter a whole number of seconds between 0 and 99.");
    }
  }
}

function setShotClkButtonState() {
  const btnRunShotClk = getElement('btnRunShotClk');
  if (!btnRunShotClk) return;
  if (shotClkEn) {
    btnRunShotClk.style.backgroundColor = '#c9535a';
    btnRunShotClk.textContent = 'Stop';
  } else {
    btnRunShotClk.style.backgroundColor = '#63de3e';
    btnRunShotClk.textContent = 'Run';
  }
}