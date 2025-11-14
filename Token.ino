String generateToken() {
  String token = "";
  for (int i = 0; i < 16; i++) {
    token += char(random(33, 126)); // Generate random ASCII characters
  }
  return token;
}
