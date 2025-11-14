void resetEEPROM() {
  int eepromSize = EEPROM.length();  // Get the size of the EEPROM
  for (int i = 0; i < eepromSize; i++) {
    EEPROM.write(i, 0);  // Write zero to each address in EEPROM
  }
  EEPROM.commit();  // Commit the changes to EEPROM
  Serial.println("EEPROM reset to zero.");
}