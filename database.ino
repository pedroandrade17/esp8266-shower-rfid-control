/*
DATABASE STRUCTURE:
- Tag (PK): varchar(10)
- Name: text
- ScansRemaining: int
- LastScanDate: text (d-m-y)
- LastScanTime: text (h:m)
- MaxScans: int
- InUse: char('Y'/'N')
*/

// send an http request to verify if the user with the scanned tag exists
validUser* verifyUserExists(String tagStr){
  String postData = "tagValue=" + tagStr;
  HTTPClient http;    //Declare object of class HTTPClient

  //http.begin(wifiClient, "http://"+(String)host+"/ESP8266_db/verifyRFID.php");              //Specify request destination
  http.begin(wifiClientUnsecure, "http://"+(String)host+":8080/verifyUser/"+(String)tagStr);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");    //Specify content-type header

  //int httpCode = http.POST(postData);   //Send the request
  int httpCode = http.GET();
  String payload = http.getString();    //Get the response payload
  Serial.println(httpCode);   //Print HTTP return code
  Serial.println(payload);
  http.end();  //Close connection

  validUser *user = &u;

  // if user does not exist end here
  if (payload == "Invalid credentials" or httpCode != 200)
    return NULL;
  
  
  std::vector<std::string> result;
  std::stringstream ss (payload.c_str());
  std::string item;
  while (getline (ss, item, '|')) {
    result.push_back (item);
  }

  //struct tm tm;
  //strptime(result[3].c_str(), "%Y-%m-%d %H:%M:%S", &tm);
  user->tagID = result[0].c_str();
  user->name = result[1].c_str();
  user->lastScanDate = result[2].c_str();
  user->lastScanTime = result[3].c_str();
  user->scansRemaining = std::stoi(result[4].c_str());
  user->maxScans = std::stoi(result[5].c_str());
  user->inUse = result[6][0]; // 'Y'/'N'
  /*
  Serial.println(user->tagID);
  Serial.println(user->name);
  Serial.println(user->scansRemaining);
  Serial.println(user->lastScanDate);
  Serial.println(user->lastScanTime);
  Serial.println(user->maxScans);
  Serial.println(user->inUse);
  */
  return user;
}

void updateDatabase(){
  //build post data with all the user information
  //String postData = "update=";
  String postData = "";
  postData += user->tagID+"|";
  postData += user->name+"|";
  postData += user->lastScanDate+"|";
  postData += user->lastScanTime+"|";
  postData += (String) user->scansRemaining+"|"; 
  postData += (String) user->maxScans+"|";
  postData += (String) user->inUse;

  HTTPClient http;    //Declare object of class HTTPClient
  //http.begin(wifiClient, "http://"+(String)host+"/ESP8266_db/updateDB.php");              //Specify request destination
  //http.begin(wifiClient, "http://"+(String)host+":8080/updateArduino/"+(String)postData);
  http.begin(wifiClientUnsecure, "http://"+(String)host+":8080/updateArduino/");
  http.addHeader("Content-Type", "text/plain");    //Specify content-type header

  int httpCode = http.POST(postData);
  Serial.println(httpCode);   //Print HTTP return code
  String payload = http.getString();    //Get the response payload
  Serial.println(payload);
  http.end();  //Close connection
}
