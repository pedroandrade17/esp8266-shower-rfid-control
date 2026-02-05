// scan for new tags
String getid() {
  // look for new cards (PICC = Proximity Integrated Circuit Card)
  if(!mfrc522.PICC_IsNewCardPresent()) {
    return "NULL";
  }
  // select one of the cards
  if(!mfrc522.PICC_ReadCardSerial()) {
    return "NULL";
  }
  String rfidTagString = "";
  for(int i=0;i<mfrc522.uid.size;i++){
    readcard[i]=mfrc522.uid.uidByte[i]; //storing the UID of the tag in readcard
    array_to_string(readcard, 4, str);
    rfidTagString = str;
  }

  mfrc522.PICC_HaltA();
  return rfidTagString;
}


// --------------------------------------------------------------------
void array_to_string(byte array[], unsigned int len, char buffer[]) {
    for (unsigned int i = 0; i < len; i++)
    {
        byte nib1 = (array[i] >> 4) & 0x0F;
        byte nib2 = (array[i] >> 0) & 0x0F;
        buffer[i*2+0] = nib1  < 0xA ? '0' + nib1  : 'A' + nib1  - 0xA;
        buffer[i*2+1] = nib2  < 0xA ? '0' + nib2  : 'A' + nib2  - 0xA;
    }
    buffer[len*2] = '\0';
}
