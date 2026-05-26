document.querySelectorAll(".tile").forEach((tile) => {
  const accent = tile.dataset.accent;
  if (accent) tile.style.setProperty("--accent", accent);
});

const dockPill = document.getElementById("dockPill");
const tabs = document.querySelectorAll(".dock-tab");

function movePill(index) {
  const dock = document.querySelector(".dock");
  const tabWidth = dock.clientWidth / tabs.length;
  dockPill.style.left = `${tabWidth * index + tabWidth * 0.18}px`;
}

tabs.forEach((tab) => {
  tab.addEventListener("click", () => {
    tabs.forEach((t) => t.classList.remove("active"));
    tab.classList.add("active");
    movePill(Number(tab.dataset.index));
  });
});

movePill(0);
window.addEventListener("resize", () => {
  const active = document.querySelector(".dock-tab.active");
  if (active) movePill(Number(active.dataset.index));
});
