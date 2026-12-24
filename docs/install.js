const confirmBoard = document.querySelector("#confirm");
const install = document.querySelector("#install");
const component = document.querySelector("esp-web-install-button");
const status = document.querySelector("#status");

if (!window.isSecureContext) {
  status.textContent = "Abrí el enlace HTTPS del instalador en Chrome o Edge.";
} else if (!("serial" in navigator)) {
  status.textContent = "Abrí esta página con Chrome o Edge de escritorio para acceder al puerto serie.";
} else {
  try {
    await import("./vendor/install-button.js");
    await customElements.whenDefined("esp-web-install-button");
    component.hidden = false;
    status.textContent = "El navegador te pedirá permiso para acceder al puerto cuando pulses el botón.";
    confirmBoard.addEventListener("change", () => {
      install.disabled = !confirmBoard.checked;
    });
    install.disabled = !confirmBoard.checked;
  } catch {
    status.textContent = "No se pudo cargar la herramienta. Recargá la página y volvé a probar.";
  }
}
