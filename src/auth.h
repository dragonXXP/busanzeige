#pragma once
// Optional password for the web page. Stored as a salted hash; browsers stay logged in with a random token.
constexpr int TOKEN_LEN = 32;
void authBegin();
bool authEnabled();
bool authPasswordOk(const char* password);
bool authTokenOk(const char* token);
const char* authToken();
bool authSetPassword(const char* password);  // "" = no password any more; logs out every browser
