const websocket = new WebSocket(`ws://${window.location.hostname}/ws`);

websocket.addEventListener("open", () => {
    console.log("Connected to ESP32");
});

const flashButton = document.getElementById("flashButton");

flashButton.addEventListener("click", () => {
	websocket.send("flash");
	console.log("javascript flash")
});
