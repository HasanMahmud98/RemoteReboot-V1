void checkHeader(){
    // Check if the body has been received
  if (server.hasArg("plain") == false) {
    server.send(400, "text/plain", "Body not received");
    return;
  }

  // Log the headers received from the request
  Serial.println("Received Headers:");
  for (int i = 0; i < server.headers(); i++) {
    Serial.println(server.headerName(i) + ": " + server.header(i));
  }

  // Check for the "API-Key" header
  if (!server.hasHeader("Header")) {
    server.send(400, "text/plain", "API Key header missing");
    return;
  }

  // Retrieve and validate the API Key
  String receivedApiKey = server.header("Header");
  Serial.println("Received API Key: " + receivedApiKey);
    if (receivedApiKey != apiKey) {
    server.send(403, "text/plain", "Invalid API key");
    return;
  }
    if (receivedApiKey != apiKey) {
    server.send(403, "text/plain", "Invalid API key");
    return;
  }
}