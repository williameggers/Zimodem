/*
   Copyright 2016-2026 Bo Zimmerman

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

     http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
*/
#ifndef ZHEADER_ZWEBSERVER_H
#define ZHEADER_ZWEBSERVER_H

#if INCLUDE_WEBSERVER

#define ZWEB_MAX_CLIENTS 2
#define ZWEB_MAX_SESSIONS 4
#define ZWEB_MAX_FORM_FIELDS 40
#define ZWEB_MAX_ERRORS 24
#define ZWEB_MAX_HEADER_BYTES 2048
#define ZWEB_MAX_BODY_BYTES 4096
#define ZWEB_MAX_HEADERS 32
#define ZWEB_MAX_RESPONSE_BODY 30000
#define ZWEB_REQUEST_TIMEOUT_MS 5000
#define ZWEB_SESSION_IDLE_MS (30UL * 60UL * 1000UL)

class ZWebClient
{
  public:
    WiFiClient client;
    bool active = false;
    bool headersParsed = false;
    bool waitingBody = false;
    unsigned long startMs = 0;
    String rawHeaders;
    String body;
    size_t contentLength = 0;
    String method;
    String path;
    String query;
    String cookieHeader;
    String contentType;
    String hostHeader;
    String extraHeaders;
};

class ZWebSession
{
  public:
    bool active = false;
    bool authenticated = false;
    String token;
    String csrf;
    unsigned long lastSeen = 0;
    String flash;
    bool flashError = false;
};

class ZWebFormField
{
  public:
    String name;
    String value;
};

class ZWebForm
{
  public:
    ZWebFormField fields[ZWEB_MAX_FORM_FIELDS];
    int count = 0;
};

class ZWebFormError
{
  public:
    String field;
    String message;
};

class ZWebFormErrors
{
  public:
    ZWebFormError items[ZWEB_MAX_ERRORS];
    int count = 0;
    void add(const char *field, const String &message);
    bool get(const char *field, String &out) const;
    bool any() const;
};

class ZWebPhonebookForm
{
  public:
    String number;
    String address;
    String notes;
    bool petscii = false;
    bool telnet = false;
    bool echo = false;
    bool secure = false;
    String flow;
};

class ZWebConfigForm
{
  public:
    String wifiSSID;
    String wifiPassword;
    bool useDHCP = true;
    String staticIP;
    String staticDNS;
    String staticGW;
    String staticSN;
    String hostname;

    String baudRate;
    String flowControl;
    bool echo = false;
    bool petscii = false;
    String eol;
    bool suppressResponses = false;
    bool numericResponses = false;
    bool longResponses = false;

    String s0Rings;
    bool autoStream = false;
    bool preserveListeners = false;
    bool telnet = false;
    String hangup;
    String busyMsg;
    String termType;
    String printerSpec;
    bool displayEnabled = false;

    bool clockEnabled = false;
    String timezone;
    String timeFormat;
    String ntpHost;

    String webPort;
};

class ZWebConfigSnapshot
{
  public:
    String wifiSSI;
    String wifiPW;
    String hostname;
    bool hasStaticIP = false;
    bool hasStaticDNS = false;
    bool hasStaticGW = false;
    bool hasStaticSN = false;
    IPAddress ipStaticIP;
    IPAddress ipStaticDNS;
    IPAddress ipStaticGW;
    IPAddress ipStaticSN;
    int baudRate = 0;
    int flowControl = 0;
    bool petscii = false;
    bool doEcho = false;
    String eoln;
    bool suppressResponses = false;
    bool numericResponses = false;
    bool longResponses = false;
    int ringCounter = 0;
    bool autoStreamMode = false;
    bool preserveListeners = false;
    bool telnetSupport = false;
    int hangupType = 0;
    String busyMsg;
    String termType;
    String printerSpec;
    bool displayEnabled = false;
    bool clockDisabled = false;
    int timeZoneCode = 0;
    String timeFormat;
    String ntpHost;
    int webServerPort = 80;
    bool packetXOn = true;
};

class ZWebServer
{
  private:
    WiFiServer *server = null;
    int serverPort = 0;
    unsigned long nextStartAttemptMs = 0;
    ZWebClient clients[ZWEB_MAX_CLIENTS];
    ZWebSession sessions[ZWEB_MAX_SESSIONS];
    String lastAuthSalt = "";
    String lastAuthHash = "";
    bool lastAuthInit = false;
    int loginFailures = 0;
    unsigned long loginLockedUntil = 0;
    bool pendingApply = false;
    unsigned long pendingApplyAt = 0;
    bool pendingWifiRestart = false;
    unsigned long pendingWifiRestartAt = 0;
    bool lastWifiUp = false;

    void handleDeferred(unsigned long now);
    void ensureListener(unsigned long now);
    void startServer(int port);
    void stopServer();
    void closeClient(ZWebClient &wc);
    void resetClient(ZWebClient &wc);
    void acceptClients(unsigned long now);
    void serviceClient(ZWebClient &wc, unsigned long now);
    bool parseRequestHeaders(ZWebClient &wc, const String &headerBlock, int &errorStatus);
    bool findHeaderEnd(const String &buf, int &pos);
    void processRequest(ZWebClient &wc, ZWebSession *session);

    ZWebSession *findSession(const String &token, unsigned long now);
    ZWebSession *sessionFromCookie(const String &cookie, unsigned long now);
    ZWebSession *createSession(bool authenticated, unsigned long now);
    void clearSession(ZWebSession &s);
    void pruneSessions(unsigned long now);
    void setSessionCookie(ZWebClient &wc, const String &token);
    void setClearSessionCookie(ZWebClient &wc);
    void consumeFlash(ZWebSession *s, String &msg, bool &isError);

    bool urlDecode(const String &in, String &out);
    bool parseFormUrlEncoded(const String &body, ZWebForm &form);
    const String *getFormValue(const ZWebForm &form, const char *name) const;
    String getFormString(const ZWebForm &form, const char *name) const;
    bool formChecked(const ZWebForm &form, const char *name) const;
    bool validateCsrf(const ZWebForm &form, ZWebSession *session) const;

    void sendHttpResponse(ZWebClient &wc, int status, const String &body, const char *contentType);
    void sendRedirect(ZWebClient &wc, const char *location);
    void sendErrorPage(ZWebClient &wc, ZWebSession *session, int status, const char *title, const String &message);
    void appendSecurityHeaders(String &headers);

    String htmlEscape(const String &in) const;
    void appendPageStart(String &out, const char *title, ZWebSession *session, bool withNav, const char *origin = nullptr);
    void appendPageEnd(String &out);
    void appendBreadcrumbs(String &out, const char *const *labels, const char *const *hrefs, int count);
    void appendFlash(String &out, const String &msg, bool isError);
    void appendErrorSummary(String &out, const ZWebFormErrors &errors);
    void appendFieldError(String &out, const ZWebFormErrors &errors, const char *field, const char *id);
    bool hasFieldError(const ZWebFormErrors &errors, const char *field) const;

    void handleStyleCss(ZWebClient &wc);
    void handleFavicon(ZWebClient &wc);
    void handleStatusGet(ZWebClient &wc, ZWebSession *session);
    void handleLoginGet(ZWebClient &wc, ZWebSession *session, unsigned long now);
    void handleLoginPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form, unsigned long now);
    void handleLogoutPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form, unsigned long now);
    void renderLoginPage(ZWebClient &wc, ZWebSession *session, const String &flashMsg, bool flashError, const ZWebFormErrors &errors, int status, unsigned long now);

    void handlePhonebookListGet(ZWebClient &wc, ZWebSession *session);
    void handlePhonebookNewGet(ZWebClient &wc, ZWebSession *session);
    void handlePhonebookNewPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void handlePhonebookEditGet(ZWebClient &wc, ZWebSession *session, const String &number);
    void handlePhonebookEditPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void handlePhonebookDeleteGet(ZWebClient &wc, ZWebSession *session, const String &number);
    void handlePhonebookDeletePost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void fillPhonebookFormFromRequest(const ZWebForm &req, ZWebPhonebookForm &form) const;
    void fillPhonebookFormFromEntry(const PhoneBookEntry *entry, ZWebPhonebookForm &form) const;
    bool validatePhonebookForm(ZWebPhonebookForm &form, bool editing, unsigned long fixedNumber, ZWebFormErrors &errors, unsigned long &numberOut, String &optionsOut) const;
    void renderPhonebookForm(ZWebClient &wc, ZWebSession *session, bool editing, const ZWebPhonebookForm &form, const ZWebFormErrors &errors, const String &originalNumber, int status);
    void renderPhonebookDelete(ZWebClient &wc, ZWebSession *session, const PhoneBookEntry *entry, const ZWebFormErrors &errors, int status);

    void handleConfigGet(ZWebClient &wc, ZWebSession *session);
    void handleConfigPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void fillConfigFormFromCurrent(ZWebConfigForm &form);
    void fillConfigFormFromRequest(const ZWebForm &req, ZWebConfigForm &form);
    bool validateConfigForm(ZWebConfigForm &form, ZWebFormErrors &errors);
    void captureConfigSnapshot(ZWebConfigSnapshot &snap);
    void restoreConfigSnapshot(const ZWebConfigSnapshot &snap);
    bool applyConfigForm(ZWebConfigForm &form, bool &networkChanged, bool &webPortChanged, bool &preserveChanged);
    void renderConfigPage(ZWebClient &wc, ZWebSession *session, const ZWebConfigForm &form, const ZWebFormErrors &errors, int status);

    void handlePasswordGet(ZWebClient &wc, ZWebSession *session);
    void handlePasswordPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void handlePasswordClearGet(ZWebClient &wc, ZWebSession *session);
    void handlePasswordClearPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form);
    void renderPasswordPage(ZWebClient &wc, ZWebSession *session, const ZWebFormErrors &errors, int status);
    void renderPasswordClearPage(ZWebClient &wc, ZWebSession *session, const ZWebFormErrors &errors, int status);

  public:
    ZWebServer();
    void loop();
    void applyConfig();
    void suspend();
    void invalidateSessions();
    static bool hashPassword(const String &password, String &saltHex, String &hashHex);
    static bool verifyPassword(const String &password, const String &saltHex, const String &hashHex);
    static bool parsePortString(const String &s, int &port);
};

#endif

#endif
