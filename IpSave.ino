void saveNetworkConfig(IPAddress ip, IPAddress gateway, IPAddress subnet, IPAddress dns) {
  // Save IP Address
  for (int i = 0; i < 4; i++) {
    EEPROM.write(IP_ADDRESS_START + i, ip[i]);            // Save IP
    EEPROM.write(IP_ADDRESS_START + 4 + i, gateway[i]);   // Save Gateway
    EEPROM.write(IP_ADDRESS_START + 8 + i, subnet[i]);    // Save Subnet
    EEPROM.write(IP_ADDRESS_START + 12 + i, dns[i]);      // Save DNS
  }
  EEPROM.commit();
}

void readNetworkConfig() {
  // Read saved IP configuration from EEPROM
  byte ip[4], gateway[4], subnet[4], dns[4];
  for (int i = 0; i < 4; i++) {
    ip[i] = EEPROM.read(IP_ADDRESS_START + i);
    gateway[i] = EEPROM.read(IP_ADDRESS_START + 4 + i);
    subnet[i] = EEPROM.read(IP_ADDRESS_START + 8 + i);
    dns[i] = EEPROM.read(IP_ADDRESS_START + 12 + i);
  }
  savedIP = IPAddress(ip[0], ip[1], ip[2], ip[3]);
  savedGateway = IPAddress(gateway[0], gateway[1], gateway[2], gateway[3]);
  savedSubnet = IPAddress(subnet[0], subnet[1], subnet[2], subnet[3]);
  savedDNS = IPAddress(dns[0], dns[1], dns[2], dns[3]);
}

bool isIPStored() {
  // Check if a valid IP is stored (e.g., not all zeros)
  return !(savedIP[0] == 0 && savedIP[1] == 0 && savedIP[2] == 0 && savedIP[3] == 0);
}

void resetNetworkConfig() {
  // Reset IP configuration in EEPROM (set all to 0)
  for (int i = 0; i < 16; i++) {
    EEPROM.write(IP_ADDRESS_START + i, 0);
  }
  EEPROM.commit();
  Serial.println("Network configuration reset. Reconnect using DHCP.");
}
