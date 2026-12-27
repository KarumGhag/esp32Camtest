const websocket = new WebSocket(`ws://${window.location.hostname}/ws`);

websocket.addEventListener("open", () => {
    console.log("Connected to ESP32");
});
