const websocket = new WebSocket(`ws://${window.location.hostname}/ws`);

const flashButton = document.getElementById("flashButton");
const captureButton = document.getElementById("captureButton");
const captureImage = document.getElementById("captureImage");
const downloadLink = document.getElementById("downloadLink");

websocket.addEventListener("open", () => {
    console.log("Connected to ESP32");
});

let imageSrc;

websocket.addEventListener("message", (event) => {
	console.log(event.data);

	if (imageSrc != null)
	{
		URL.revokeObjectURL(imageSrc);
	}

	imageSrc = URL.createObjectURL(event.data);
	captureImage.src = imageSrc;
	downloadLink.href = imageSrc;
});


flashButton.addEventListener("click", () => {
	websocket.send("flash");
	console.log("javascript flash")
});


captureButton.addEventListener("click", () => {
	websocket.send("capture");
	console.log("javascript capture");
});
