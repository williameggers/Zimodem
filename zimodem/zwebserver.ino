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

#if INCLUDE_WEBSERVER

#if defined(ZIMODEM_ESP32)
# include <mbedtls/pkcs5.h>
# include <mbedtls/md.h>
# include <esp_random.h>
#endif

static const char zwebCss[] PROGMEM = R"ZCSS(
:root{color-scheme:light}
*{box-sizing:border-box}
html{font-family:system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;font-size:100%;line-height:1.5;color:#0b0c0c;background:#fff}
body{margin:0}
a{color:#1d70b8;text-underline-offset:.15em}
a:hover{color:#003078}
a:focus,button:focus,input:focus,select:focus,textarea:focus{outline:3px solid #ffdd00;outline-offset:0}
.skip-link{position:absolute;left:-9999px;top:0;background:#ffdd00;color:#0b0c0c;padding:8px 16px;z-index:100}
.skip-link:focus{left:0}
.site-header{background:#0b0c0c;color:#fff;border-bottom:4px solid #1d70b8}
.site-header .container{display:flex;flex-wrap:wrap;align-items:center;gap:8px 24px;padding-top:8px;padding-bottom:8px}
.site-brand{font-weight:700;font-size:1.25rem;letter-spacing:.02em}
.site-nav ul{list-style:none;margin:0;padding:0;display:flex;flex-wrap:wrap;gap:4px 16px}
.site-nav li{display:flex;align-items:center}
.site-nav a,.nav-button{color:#fff;background:none;border:0;font:inherit;text-decoration:underline;padding:8px 0;cursor:pointer;display:inline-block;min-height:44px}
.site-nav a:hover,.nav-button:hover{color:#ffdd00}
.nav-form{margin:0}
.container{max-width:960px;margin:0 auto;padding-left:16px;padding-right:16px}
main{padding-top:16px;padding-bottom:32px;min-height:60vh}
h1{font-size:2rem;line-height:1.2;margin:0 0 24px;font-weight:700}
h2{font-size:1.35rem;margin:24px 0 12px;font-weight:700}
h3{font-size:1.1rem;margin:16px 0 8px}
p{margin:0 0 16px;max-width:66ch}
.breadcrumbs{list-style:none;display:flex;flex-wrap:wrap;gap:8px;margin:0 0 16px;padding:0;font-size:.9rem}
.breadcrumbs li{display:flex;align-items:center;gap:8px}
.breadcrumbs li+li::before{content:"/";color:#505a5f}
table{border-collapse:collapse;width:100%;font-size:.95rem}
th,td{text-align:left;vertical-align:top;padding:8px 12px;border-bottom:1px solid #b1b4b6}
th{font-weight:700}
.table-wrap{overflow-x:auto;margin-bottom:24px}
.form-group{margin-bottom:24px}
fieldset{margin:0 0 24px;padding:16px;border:1px solid #b1b4b6;min-width:0}
legend{font-size:1.2rem;font-weight:700;padding:0 4px}
label{display:block;font-weight:700;margin-bottom:4px}
.hint{color:#505a5f;margin:0 0 8px;font-size:.95rem}
input[type=text],input[type=password],input[type=number],select,textarea{font:inherit;color:#0b0c0c;background:#fff;width:100%;max-width:32rem;padding:8px;border:2px solid #0b0c0c;border-radius:0;min-height:44px}
textarea{min-height:120px}
input[type=checkbox]{width:24px;height:24px;margin:0;accent-color:#0b0c0c}
.checkbox-label{display:flex;align-items:center;gap:8px;font-weight:400;margin-bottom:8px}
.button{font:inherit;font-weight:700;display:inline-block;padding:10px 16px;min-height:44px;border:2px solid transparent;border-radius:0;background:#00703c;color:#fff;cursor:pointer;text-decoration:none;line-height:1.2}
.button:hover{background:#005a30}
.button-secondary{background:#f3f2f1;color:#0b0c0c;border-color:#0b0c0c;text-decoration:none}
.button-secondary:hover{background:#dbdad9}
.button-danger{background:#d4351c;color:#fff}
.button-danger:hover{background:#aa2a16}
.actions{display:flex;flex-wrap:wrap;gap:16px;align-items:center;margin-top:16px}
.error-summary{border:4px solid #d4351c;padding:16px;margin:0 0 24px}
.error-summary h2{margin:0 0 8px;font-size:1.2rem}
.error-summary ul{margin:0;padding-left:20px}
.error-summary li{margin-bottom:4px}
.field-error{color:#d4351c;font-weight:700;margin:4px 0 0}
.form-group-error{border-left:4px solid #d4351c;padding-left:12px}
.notice{border:2px solid #0b0c0c;border-left-width:8px;padding:12px 16px;margin:0 0 24px}
.notice-success{border-color:#00703c}
.notice-error{border-color:#d4351c}
.warning-text{border-left:8px solid #d4351c;background:#fff;padding:12px 16px;margin:0 0 24px}
.warning-text strong{display:block;margin-bottom:4px}
.static-value{font-weight:700;margin:0 0 16px}
.site-footer{border-top:1px solid #b1b4b6;padding:16px 0;color:#505a5f;font-size:.9rem}
@media (max-width:640px){h1{font-size:1.6rem}.site-header .container{flex-direction:column;align-items:flex-start}.actions{flex-direction:column;align-items:stretch}}
)ZCSS";

static const char *zwebStatusReason(int status)
{
  switch(status)
  {
    case 200: return "OK";
    case 204: return "No Content";
    case 303: return "See Other";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 413: return "Payload Too Large";
    case 415: return "Unsupported Media Type";
    case 429: return "Too Many Requests";
    case 500: return "Internal Server Error";
    default: return "Error";
  }
}

static void zwebFillRandom(uint8_t *buf, size_t len)
{
#if defined(ZIMODEM_ESP32)
  esp_fill_random(buf, len);
#else
  for(size_t i=0; i<len; i++)
    buf[i] = (uint8_t)random(256);
#endif
}

static int zwebHexVal(char c)
{
  if((c >= '0') && (c <= '9')) return (int)(c - '0');
  if((c >= 'a') && (c <= 'f')) return (int)(c - 'a' + 10);
  if((c >= 'A') && (c <= 'F')) return (int)(c - 'A' + 10);
  return -1;
}

static void zwebBytesToHex(const uint8_t *in, size_t len, char *out)
{
  static const char hex[] = "0123456789ABCDEF";
  for(size_t i=0; i<len; i++)
  {
    out[i*2] = hex[(in[i] >> 4) & 0x0F];
    out[i*2+1] = hex[in[i] & 0x0F];
  }
  out[len*2] = 0;
}

static bool zwebHexToBytes(const char *in, uint8_t *out, size_t outLen)
{
  if(strlen(in) != outLen*2)
    return false;
  for(size_t i=0; i<outLen; i++)
  {
    int hi = zwebHexVal(in[i*2]);
    int lo = zwebHexVal(in[i*2+1]);
    if((hi < 0) || (lo < 0))
      return false;
    out[i] = (uint8_t)((hi << 4) | lo);
  }
  return true;
}

static bool zwebConstantTimeEquals(const uint8_t *a, const uint8_t *b, size_t len)
{
  uint8_t diff = 0;
  for(size_t i=0; i<len; i++)
    diff |= (uint8_t)(a[i] ^ b[i]);
  return diff == 0;
}

static void zwebZeroString(String &s)
{
  for(unsigned int i=0; i<s.length(); i++)
    s.setCharAt(i,0);
  s = "";
}

static bool zwebIsDigits(const String &s)
{
  if(s.length() == 0)
    return false;
  for(unsigned int i=0; i<s.length(); i++)
  {
    if((s[i] < '0') || (s[i] > '9'))
      return false;
  }
  return true;
}

static bool zwebParseIPAddr(const String &in, IPAddress &out)
{
  String t = in;
  t.trim();
  if((t.length() < 7) || (t.length() > 15))
    return false;
  uint8_t octets[4];
  int octetIndex = 0;
  int value = 0;
  int digits = 0;
  bool leadingZero = false;
  for(unsigned int i = 0; i < t.length(); i++)
  {
    char c = t[i];
    if(c == '.')
    {
      if((digits == 0) || (octetIndex >= 3))
        return false;
      octets[octetIndex++] = (uint8_t)value;
      value = 0;
      digits = 0;
      leadingZero = false;
    }
    else
    if((c >= '0') && (c <= '9'))
    {
      if(digits > 0)
      {
        if(leadingZero)
          return false;
      }
      else
      {
        leadingZero = (c == '0');
      }
      digits++;
      if(digits > 3)
        return false;
      value = (value * 10) + (c - '0');
      if(value > 255)
        return false;
    }
    else
      return false;
  }
  if((digits == 0) || (octetIndex != 3))
    return false;
  octets[octetIndex] = (uint8_t)value;
  out = IPAddress(octets[0], octets[1], octets[2], octets[3]);
  return true;
}

static String zwebExtractHost(const String &hostHeader)
{
  String h = hostHeader;
  h.trim();
  if((h.length() == 0) || (h.length() > 260))
    return "";
  String host = "";
  String portPart = "";
  bool hasPort = false;
  if(h[0] == '[')
  {
    int end = h.indexOf(']');
    if(end < 2)
      return "";
    String inside = h.substring(1, end);
    for(unsigned int i=0; i<inside.length(); i++)
    {
      char c = inside[i];
      if(!(((c >= '0') && (c <= '9')) ||
           ((c >= 'a') && (c <= 'f')) ||
           ((c >= 'A') && (c <= 'F')) ||
           (c == ':') || (c == '.')))
        return "";
    }
    host = h.substring(0, end + 1);
    if((end + 1) < (int)h.length())
    {
      if(h[end + 1] != ':')
        return "";
      hasPort = true;
      portPart = h.substring(end + 2);
    }
  }
  else
  {
    int colon = h.indexOf(':');
    if(colon >= 0)
    {
      if(h.indexOf(':', colon + 1) >= 0)
        return "";
      host = h.substring(0, colon);
      hasPort = true;
      portPart = h.substring(colon + 1);
    }
    else
      host = h;
    host.trim();
    if((host.length() == 0) || (host.length() > 253))
      return "";
    for(unsigned int i=0; i<host.length(); i++)
    {
      char c = host[i];
      if(!(((c >= '0') && (c <= '9')) ||
           ((c >= 'a') && (c <= 'z')) ||
           ((c >= 'A') && (c <= 'Z')) ||
           (c == '.') || (c == '-') || (c == '_')))
        return "";
    }
  }
  if(hasPort)
  {
    if((portPart.length() == 0) || (portPart.length() > 5))
      return "";
    long pv = 0;
    for(unsigned int i=0; i<portPart.length(); i++)
    {
      char c = portPart[i];
      if((c < '0') || (c > '9'))
        return "";
      pv = (pv * 10) + (c - '0');
      if(pv > 65535)
        return "";
    }
    if((pv < 1) || (pv > 65535))
      return "";
  }
  return host;
}

static void zwebRandomHex(char *out, size_t bytes)
{
  uint8_t buf[16];
  if(bytes > sizeof(buf))
    bytes = sizeof(buf);
  zwebFillRandom(buf, bytes);
  zwebBytesToHex(buf, bytes, out);
  memset(buf, 0, sizeof(buf));
}

#if defined(ZIMODEM_ESP32)
static bool zwebPbkdf2(const String &password, const uint8_t *salt, size_t saltLen, uint8_t *key, size_t keyLen)
{
  const mbedtls_md_info_t *mdInfo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  if(mdInfo == nullptr)
    return false;
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  if(mbedtls_md_setup(&ctx, mdInfo, 1) != 0)
  {
    mbedtls_md_free(&ctx);
    return false;
  }
  int ret = mbedtls_pkcs5_pbkdf2_hmac(&ctx,
      (const unsigned char *)password.c_str(), password.length(),
      salt, saltLen, 4096, (uint32_t)keyLen, key);
  mbedtls_md_free(&ctx);
  return ret == 0;
}
#endif

void ZWebFormErrors::add(const char *field, const String &message)
{
  if(count >= ZWEB_MAX_ERRORS)
    return;
  items[count].field = field;
  items[count].message = message;
  count++;
}

bool ZWebFormErrors::get(const char *field, String &out) const
{
  for(int i=0; i<count; i++)
  {
    if(items[i].field == field)
    {
      out = items[i].message;
      return true;
    }
  }
  return false;
}

bool ZWebFormErrors::any() const
{
  return count > 0;
}

ZWebServer::ZWebServer()
{
  server = null;
  serverPort = 0;
  nextStartAttemptMs = 0;
  lastAuthSalt = "";
  lastAuthHash = "";
  lastAuthInit = false;
  loginFailures = 0;
  loginLockedUntil = 0;
  pendingApply = false;
  pendingApplyAt = 0;
  pendingWifiRestart = false;
  pendingWifiRestartAt = 0;
  lastWifiUp = false;
}

void ZWebServer::suspend()
{
  if(server != null)
    stopServer();
  nextStartAttemptMs = 0;
}

bool ZWebServer::hashPassword(const String &password, String &saltHex, String &hashHex)
{
#if defined(ZIMODEM_ESP32)
  uint8_t salt[16];
  uint8_t key[32];
  zwebFillRandom(salt, sizeof(salt));
  if(!zwebPbkdf2(password, salt, sizeof(salt), key, sizeof(key)))
  {
    memset(salt, 0, sizeof(salt));
    memset(key, 0, sizeof(key));
    return false;
  }
  char saltBuf[33];
  char hashBuf[65];
  zwebBytesToHex(salt, sizeof(salt), saltBuf);
  zwebBytesToHex(key, sizeof(key), hashBuf);
  saltHex = saltBuf;
  hashHex = hashBuf;
  memset(salt, 0, sizeof(salt));
  memset(key, 0, sizeof(key));
  memset(saltBuf, 0, sizeof(saltBuf));
  memset(hashBuf, 0, sizeof(hashBuf));
  return true;
#else
  (void)password;
  (void)saltHex;
  (void)hashHex;
  return false;
#endif
}

bool ZWebServer::verifyPassword(const String &password, const String &saltHex, const String &hashHex)
{
#if defined(ZIMODEM_ESP32)
  if((saltHex.length() != 32) || (hashHex.length() != 64))
    return false;
  uint8_t salt[16];
  uint8_t expected[32];
  uint8_t actual[32];
  if(!zwebHexToBytes(saltHex.c_str(), salt, sizeof(salt)))
    return false;
  if(!zwebHexToBytes(hashHex.c_str(), expected, sizeof(expected)))
  {
    memset(salt, 0, sizeof(salt));
    return false;
  }
  bool ok = zwebPbkdf2(password, salt, sizeof(salt), actual, sizeof(actual));
  bool same = false;
  if(ok)
    same = zwebConstantTimeEquals(actual, expected, sizeof(expected));
  memset(salt, 0, sizeof(salt));
  memset(expected, 0, sizeof(expected));
  memset(actual, 0, sizeof(actual));
  return same;
#else
  (void)password;
  (void)saltHex;
  (void)hashHex;
  return false;
#endif
}

bool ZWebServer::parsePortString(const String &input, int &port)
{
  String s = input;
  s.trim();
  if((s.length() < 1) || (s.length() > 5))
    return false;
  long val = 0;
  for(unsigned int i=0; i<s.length(); i++)
  {
    char c = s[i];
    if((c < '0') || (c > '9'))
      return false;
    val = (val * 10) + (c - '0');
    if(val > 65535)
      return false;
  }
  if((val < 1) || (val > 65535))
    return false;
  port = (int)val;
  return true;
}

void ZWebServer::invalidateSessions()
{
  for(int i=0; i<ZWEB_MAX_SESSIONS; i++)
    clearSession(sessions[i]);
}

void ZWebServer::clearSession(ZWebSession &s)
{
  zwebZeroString(s.token);
  zwebZeroString(s.csrf);
  zwebZeroString(s.flash);
  s.flashError = false;
  s.authenticated = false;
  s.lastSeen = 0;
  s.active = false;
}

void ZWebServer::pruneSessions(unsigned long now)
{
  for(int i=0; i<ZWEB_MAX_SESSIONS; i++)
  {
    if(sessions[i].active && ((unsigned long)(now - sessions[i].lastSeen) > ZWEB_SESSION_IDLE_MS))
      clearSession(sessions[i]);
  }
}

ZWebSession *ZWebServer::findSession(const String &token, unsigned long now)
{
  if((token.length() != 32) || (token.length() == 0))
    return null;
  for(int i=0; i<ZWEB_MAX_SESSIONS; i++)
  {
    if(sessions[i].active && (sessions[i].token == token))
    {
      if((unsigned long)(now - sessions[i].lastSeen) > ZWEB_SESSION_IDLE_MS)
      {
        clearSession(sessions[i]);
        return null;
      }
      sessions[i].lastSeen = now;
      return &sessions[i];
    }
  }
  return null;
}

ZWebSession *ZWebServer::sessionFromCookie(const String &cookie, unsigned long now)
{
  int start = 0;
  while(start < (int)cookie.length())
  {
    int semi = cookie.indexOf(';', start);
    if(semi < 0)
      semi = cookie.length();
    String part = cookie.substring(start, semi);
    part.trim();
    if(part.length() > 0)
    {
      int eq = part.indexOf('=');
      if(eq > 0)
      {
        String name = part.substring(0, eq);
        name.trim();
        if(name == "zw_session")
        {
          String val = part.substring(eq + 1);
          val.trim();
          return findSession(val, now);
        }
      }
    }
    start = semi + 1;
  }
  return null;
}

ZWebSession *ZWebServer::createSession(bool authenticated, unsigned long now)
{
  pruneSessions(now);
  int slot = -1;
  for(int i=0; i<ZWEB_MAX_SESSIONS; i++)
  {
    if(!sessions[i].active)
    {
      slot = i;
      break;
    }
  }
  if(slot < 0)
  {
    int oldest = 0;
    unsigned long oldestAge = 0;
    for(int i=0; i<ZWEB_MAX_SESSIONS; i++)
    {
      unsigned long age = (unsigned long)(now - sessions[i].lastSeen);
      if((i == 0) || (age > oldestAge))
      {
        oldest = i;
        oldestAge = age;
      }
    }
    slot = oldest;
    clearSession(sessions[slot]);
  }
  char tokenBuf[33];
  char csrfBuf[33];
  zwebRandomHex(tokenBuf, 16);
  zwebRandomHex(csrfBuf, 16);
  ZWebSession &s = sessions[slot];
  s.active = true;
  s.authenticated = authenticated;
  s.token = tokenBuf;
  s.csrf = csrfBuf;
  s.lastSeen = now;
  s.flash = "";
  s.flashError = false;
  memset(tokenBuf, 0, sizeof(tokenBuf));
  memset(csrfBuf, 0, sizeof(csrfBuf));
  return &s;
}

void ZWebServer::setSessionCookie(ZWebClient &wc, const String &token)
{
  wc.extraHeaders += "Set-Cookie: zw_session=";
  wc.extraHeaders += token;
  wc.extraHeaders += "; Path=/; HttpOnly; SameSite=Strict\r\n";
}

void ZWebServer::setClearSessionCookie(ZWebClient &wc)
{
  wc.extraHeaders += "Set-Cookie: zw_session=; Path=/; Max-Age=0; HttpOnly; SameSite=Strict\r\n";
}

void ZWebServer::consumeFlash(ZWebSession *s, String &msg, bool &isError)
{
  msg = "";
  isError = false;
  if(s != null)
  {
    if(s->flash.length() > 0)
    {
      msg = s->flash;
      isError = s->flashError;
    }
    s->flash = "";
    s->flashError = false;
  }
}

bool ZWebServer::urlDecode(const String &in, String &out)
{
  out = "";
  out.reserve(in.length());
  for(unsigned int i=0; i<in.length(); i++)
  {
    char c = in[i];
    if(c == '+')
      out += ' ';
    else if(c == '%')
    {
      if(i + 2 >= in.length())
        return false;
      int hi = zwebHexVal(in[i+1]);
      int lo = zwebHexVal(in[i+2]);
      if((hi < 0) || (lo < 0))
        return false;
      char d = (char)((hi << 4) | lo);
      if(d == 0)
        return false;
      out += d;
      i += 2;
    }
    else
      out += c;
  }
  return true;
}

bool ZWebServer::parseFormUrlEncoded(const String &body, ZWebForm &form)
{
  form.count = 0;
  if(body.length() == 0)
    return true;
  int start = 0;
  while(start <= (int)body.length())
  {
    int amp = body.indexOf('&', start);
    if(amp < 0)
      amp = body.length();
    if(amp > start)
    {
      if(form.count >= ZWEB_MAX_FORM_FIELDS)
        return false;
      String pair = body.substring(start, amp);
      int eq = pair.indexOf('=');
      String rawName;
      String rawValue;
      if(eq < 0)
      {
        rawName = pair;
        rawValue = "";
      }
      else
      {
        rawName = pair.substring(0, eq);
        rawValue = pair.substring(eq + 1);
      }
      String name;
      String value;
      if(!urlDecode(rawName, name))
        return false;
      if(!urlDecode(rawValue, value))
        return false;
      form.fields[form.count].name = name;
      form.fields[form.count].value = value;
      form.count++;
    }
    if(amp >= (int)body.length())
      break;
    start = amp + 1;
  }
  return true;
}

const String *ZWebServer::getFormValue(const ZWebForm &form, const char *name) const
{
  for(int i=0; i<form.count; i++)
  {
    if(form.fields[i].name == name)
      return &form.fields[i].value;
  }
  return null;
}

String ZWebServer::getFormString(const ZWebForm &form, const char *name) const
{
  const String *v = getFormValue(form, name);
  if(v == null)
    return "";
  return *v;
}

bool ZWebServer::formChecked(const ZWebForm &form, const char *name) const
{
  const String *v = getFormValue(form, name);
  if(v == null)
    return false;
  return ((*v == "1") || (*v == "on") || (*v == "true"));
}

bool ZWebServer::validateCsrf(const ZWebForm &form, ZWebSession *session) const
{
  if(session == null)
    return false;
  String supplied = getFormString(form, "_csrf");
  if((supplied.length() != session->csrf.length()) || (supplied.length() == 0))
    return false;
  uint8_t diff = 0;
  for(unsigned int i=0; i<supplied.length(); i++)
    diff |= (uint8_t)(supplied[i] ^ session->csrf[i]);
  return diff == 0;
}

String ZWebServer::htmlEscape(const String &in) const
{
  String out = "";
  out.reserve(in.length());
  for(unsigned int i=0; i<in.length(); i++)
  {
    char c = in[i];
    switch(c)
    {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default:
        if((c == '\n') || (c == '\r') || ((c >= 0x20) && (c != 0x7F)))
          out += c;
        else
          out += ' ';
        break;
    }
  }
  return out;
}

void ZWebServer::appendSecurityHeaders(String &headers)
{
  headers += "Cache-Control: no-store\r\n";
  headers += "X-Content-Type-Options: nosniff\r\n";
  headers += "X-Frame-Options: DENY\r\n";
  headers += "Referrer-Policy: no-referrer\r\n";
  headers += "Content-Security-Policy: default-src 'none'; style-src 'self'; form-action 'self'; base-uri 'none'; frame-ancestors 'none'\r\n";
}

void ZWebServer::sendHttpResponse(ZWebClient &wc, int status, const String &body, const char *contentType)
{
  if(!wc.active)
    return;
  String headers = "HTTP/1.1 ";
  headers += String(status);
  headers += " ";
  headers += zwebStatusReason(status);
  headers += "\r\n";
  if((contentType != nullptr) && (status != 204))
  {
    headers += "Content-Type: ";
    headers += contentType;
    headers += "\r\n";
  }
  if(status != 204)
  {
    headers += "Content-Length: ";
    headers += String((unsigned long)body.length());
    headers += "\r\n";
  }
  headers += "Connection: close\r\n";
  appendSecurityHeaders(headers);
  if(wc.extraHeaders.length() > 0)
    headers += wc.extraHeaders;
  headers += "\r\n";
  if(wc.client.connected())
  {
    wc.client.write((const uint8_t *)headers.c_str(), headers.length());
    if((status != 204) && (body.length() > 0))
      wc.client.write((const uint8_t *)body.c_str(), body.length());
    wc.client.flush();
  }
  closeClient(wc);
}

void ZWebServer::sendRedirect(ZWebClient &wc, const char *location)
{
  if(!wc.active)
    return;
  String headers = "HTTP/1.1 303 See Other\r\n";
  headers += "Location: ";
  headers += location;
  headers += "\r\nContent-Length: 0\r\nConnection: close\r\n";
  appendSecurityHeaders(headers);
  if(wc.extraHeaders.length() > 0)
    headers += wc.extraHeaders;
  headers += "\r\n";
  if(wc.client.connected())
  {
    wc.client.write((const uint8_t *)headers.c_str(), headers.length());
    wc.client.flush();
  }
  closeClient(wc);
}

void ZWebServer::appendPageStart(String &out, const char *title, ZWebSession *session, bool withNav, const char *origin)
{
  String base = "";
  if(origin != null)
    base = origin;
  String baseEsc = htmlEscape(base);
  out = "";
  out += "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n<title>";
  out += htmlEscape(String(title));
  out += " - Zimodem</title>\n<link rel=\"stylesheet\" href=\"";
  out += baseEsc;
  out += "/style.css\">\n</head>\n<body>\n<a class=\"skip-link\" href=\"#main\">Skip to main content</a>\n<header class=\"site-header\">\n<div class=\"container\">\n<div class=\"site-brand\">Zimodem</div>\n";
  if(withNav && (session != null))
  {
    out += "<nav class=\"site-nav\" aria-label=\"Primary\">\n<ul>\n<li><a href=\"";
    out += baseEsc;
    out += "/\">Status</a></li>\n<li><a href=\"";
    out += baseEsc;
    out += "/phonebook\">Phonebook</a></li>\n<li><a href=\"";
    out += baseEsc;
    out += "/config\">Configuration</a></li>\n";
    if(commandMode.webPasswordHash.length() > 0)
    {
      out += "<li><form class=\"nav-form\" method=\"post\" action=\"";
      out += baseEsc;
      out += "/logout\"><input type=\"hidden\" name=\"_csrf\" value=\"";
      out += htmlEscape(session->csrf);
      out += "\"><button type=\"submit\" class=\"nav-button\">Sign out</button></form></li>\n";
    }
    out += "</ul>\n</nav>\n";
  }
  out += "</div>\n</header>\n<main id=\"main\" class=\"container\">\n";
}

void ZWebServer::appendPageEnd(String &out)
{
  out += "</main>\n<footer class=\"site-footer\"><div class=\"container\">Zimodem web configuration</div></footer>\n</body>\n</html>\n";
}

void ZWebServer::appendBreadcrumbs(String &out, const char *const *labels, const char *const *hrefs, int count)
{
  if(count <= 0)
    return;
  out += "<nav aria-label=\"Breadcrumb\"><ol class=\"breadcrumbs\">";
  for(int i=0; i<count; i++)
  {
    out += "<li>";
    if(hrefs[i] != nullptr)
    {
      out += "<a href=\"";
      out += hrefs[i];
      out += "\">";
      out += labels[i];
      out += "</a>";
    }
    else
      out += labels[i];
    out += "</li>";
  }
  out += "</ol></nav>\n";
}

void ZWebServer::appendFlash(String &out, const String &msg, bool isError)
{
  if(msg.length() == 0)
    return;
  out += "<div class=\"notice ";
  out += isError ? "notice-error" : "notice-success";
  out += "\" role=\"";
  out += isError ? "alert" : "status";
  out += "\"><p><strong>";
  out += isError ? "Error" : "Success";
  out += ":</strong> ";
  out += htmlEscape(msg);
  out += "</p></div>\n";
}

void ZWebServer::appendErrorSummary(String &out, const ZWebFormErrors &errors)
{
  if(!errors.any())
    return;
  out += "<div class=\"error-summary\" role=\"alert\" aria-labelledby=\"error-summary-title\">\n<h2 id=\"error-summary-title\">There is a problem</h2>\n<ul>\n";
  for(int i=0; i<errors.count; i++)
  {
    out += "<li>";
    if(errors.items[i].field.length() > 0)
    {
      out += "<a href=\"#";
      out += htmlEscape(errors.items[i].field);
      out += "\">";
      out += htmlEscape(errors.items[i].message);
      out += "</a>";
    }
    else
      out += htmlEscape(errors.items[i].message);
    out += "</li>\n";
  }
  out += "</ul>\n</div>\n";
}

void ZWebServer::appendFieldError(String &out, const ZWebFormErrors &errors, const char *field, const char *id)
{
  String msg;
  if(errors.get(field, msg))
  {
    out += "<p class=\"field-error\" id=\"";
    out += id;
    out += "-error\">";
    out += htmlEscape(msg);
    out += "</p>\n";
  }
}

bool ZWebServer::hasFieldError(const ZWebFormErrors &errors, const char *field) const
{
  String msg;
  return errors.get(field, msg);
}

void ZWebServer::sendErrorPage(ZWebClient &wc, ZWebSession *session, int status, const char *title, const String &message)
{
  String body;
  bool withNav = (session != null) && (session->authenticated || (commandMode.webPasswordHash.length() == 0));
  appendPageStart(body, title, session, withNav);
  body += "<h1>";
  body += htmlEscape(String(title));
  body += "</h1>\n<div class=\"notice notice-error\" role=\"alert\"><p>";
  body += htmlEscape(message);
  body += "</p></div>\n<p><a href=\"/\">Return to status</a></p>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handleStyleCss(ZWebClient &wc)
{
  String body;
  size_t len = strlen_P(zwebCss);
  body.reserve((unsigned int)len);
  for(size_t i=0; i<len; i++)
    body += (char)pgm_read_byte(zwebCss + i);
  sendHttpResponse(wc, 200, body, "text/css; charset=utf-8");
}

void ZWebServer::handleFavicon(ZWebClient &wc)
{
  sendHttpResponse(wc, 204, String(), nullptr);
}

void ZWebServer::handleStatusGet(ZWebClient &wc, ZWebSession *session)
{
  String body;
  appendPageStart(body, "Status", session, true);
  const char *crumbs[] = { "Status" };
  const char *hrefs[] = { nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 1);
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  appendFlash(body, flash, flashError);
  body += "<h1>Status</h1>\n";

  bool hasPassword = commandMode.webPasswordHash.length() > 0;
  if(!hasPassword)
  {
    body += "<div class=\"warning-text\"><strong>Warning</strong>No web password is set. Anyone on the local network can view and change these settings. Set a password from Configuration or from the serial configuration menu.</div>\n";
  }

  String ipStr = "Not connected";
  if(WiFi.status() == WL_CONNECTED)
    ipStr = WiFi.localIP().toString();
  String wifiStatus = (WiFi.status() == WL_CONNECTED) ? "Connected" : "Disconnected";
  String ssidStr = (wifiSSI.length() > 0) ? wifiSSI : "(not configured)";
  String hostStr = (hostname.length() > 0) ? hostname : "(default)";
  String webState = commandMode.webServerEnabled ? ((server != null) ? "Enabled (listening)" : "Enabled (not listening)") : "Disabled";
  String authState = hasPassword ? "Password set" : "No password (open)";
  unsigned long uptimeSecs = millis() / 1000UL;
  String uptime = "";
  unsigned long days = uptimeSecs / 86400UL;
  uptimeSecs %= 86400UL;
  unsigned long hours = uptimeSecs / 3600UL;
  uptimeSecs %= 3600UL;
  unsigned long mins = uptimeSecs / 60UL;
  unsigned long secs = uptimeSecs % 60UL;
  if(days > 0)
  {
    uptime += String(days);
    uptime += "d ";
  }
  uptime += String(hours);
  uptime += "h ";
  uptime += String(mins);
  uptime += "m ";
  uptime += String(secs);
  uptime += "s";

  String listenerPorts = "";
  WiFiServerNode *s = servs;
  while(s != null)
  {
    if(listenerPorts.length() > 0)
      listenerPorts += ", ";
    listenerPorts += String(s->port);
    s = s->next;
  }
  if(listenerPorts.length() == 0)
    listenerPorts = "None";

  int pbCount = 0;
  PhoneBookEntry *pb = phonebook;
  while(pb != null)
  {
    pbCount++;
    pb = pb->next;
  }

  body += "<div class=\"table-wrap\"><table>\n<tbody>\n";
  body += "<tr><th scope=\"row\">Firmware version</th><td>";
  body += htmlEscape(String(ZIMODEM_VERSION));
  body += "</td></tr>\n<tr><th scope=\"row\">IP address</th><td>";
  body += htmlEscape(ipStr);
  body += "</td></tr>\n<tr><th scope=\"row\">Wi-Fi status</th><td>";
  body += htmlEscape(wifiStatus);
  body += "</td></tr>\n<tr><th scope=\"row\">Wi-Fi network</th><td>";
  body += htmlEscape(ssidStr);
  body += "</td></tr>\n<tr><th scope=\"row\">Hostname</th><td>";
  body += htmlEscape(hostStr);
  body += "</td></tr>\n<tr><th scope=\"row\">Web server</th><td>";
  body += htmlEscape(webState);
  body += "</td></tr>\n<tr><th scope=\"row\">Web port</th><td>";
  body += String(commandMode.webServerPort);
  body += "</td></tr>\n<tr><th scope=\"row\">Authentication</th><td>";
  body += htmlEscape(authState);
  body += "</td></tr>\n<tr><th scope=\"row\">Uptime</th><td>";
  body += htmlEscape(uptime);
  body += "</td></tr>\n<tr><th scope=\"row\">Free heap</th><td>";
  body += String((unsigned long)ESP.getFreeHeap());
  body += " bytes</td></tr>\n<tr><th scope=\"row\">BBS listener ports</th><td>";
  body += htmlEscape(listenerPorts);
  body += "</td></tr>\n<tr><th scope=\"row\">Phonebook entries</th><td>";
  body += String(pbCount);
  body += "</td></tr>\n</tbody>\n</table></div>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, 200, body, "text/html; charset=utf-8");
}

void ZWebServer::renderLoginPage(ZWebClient &wc, ZWebSession *session, const String &flashMsg, bool flashError, const ZWebFormErrors &errors, int status, unsigned long now)
{
  (void)now;
  String body;
  appendPageStart(body, "Sign in", session, false);
  const char *crumbs[] = { "Sign in" };
  const char *hrefs[] = { nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 1);
  appendFlash(body, flashMsg, flashError);
  body += "<h1>Sign in</h1>\n";
  appendErrorSummary(body, errors);
  body += "<form method=\"post\" action=\"/login\" id=\"login-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n<div class=\"form-group";
  if(hasFieldError(errors, "password"))
    body += " form-group-error";
  body += "\">\n<label for=\"password\">Web password</label>\n";
  body += "<p class=\"hint\" id=\"password-hint\">Enter the web password to continue.</p>\n";
  if(hasFieldError(errors, "password"))
  {
    body += "<input type=\"password\" id=\"password\" name=\"password\" autocomplete=\"current-password\" required aria-invalid=\"true\" aria-describedby=\"password-hint password-error\">\n";
  }
  else
  {
    body += "<input type=\"password\" id=\"password\" name=\"password\" autocomplete=\"current-password\" required aria-describedby=\"password-hint\">\n";
  }
  appendFieldError(body, errors, "password", "password");
  body += "</div>\n<div class=\"actions\"><button type=\"submit\" class=\"button\">Sign in</button></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handleLoginGet(ZWebClient &wc, ZWebSession *session, unsigned long now)
{
  if(commandMode.webPasswordHash.length() == 0)
  {
    sendRedirect(wc, "/");
    return;
  }
  if((session != null) && session->authenticated)
  {
    sendRedirect(wc, "/");
    return;
  }
  if(session == null)
  {
    session = createSession(false, now);
    if(session == null)
    {
      sendErrorPage(wc, null, 500, "Internal error", "Could not create a session.");
      return;
    }
    setSessionCookie(wc, session->token);
  }
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  ZWebFormErrors noErrors;
  renderLoginPage(wc, session, flash, flashError, noErrors, 200, now);
}

void ZWebServer::handleLoginPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form, unsigned long now)
{
  if(commandMode.webPasswordHash.length() == 0)
  {
    sendRedirect(wc, "/");
    return;
  }
  if(loginLockedUntil != 0)
  {
    if((int32_t)(now - loginLockedUntil) < 0)
    {
      ZWebFormErrors errors;
      errors.add("password", "Too many failed attempts. Try again later.");
      renderLoginPage(wc, session, "", false, errors, 429, now);
      return;
    }
    loginFailures = 0;
    loginLockedUntil = 0;
  }
  String password = getFormString(form, "password");
  bool ok = false;
  if((password.length() > 0) && (password.length() <= 64))
  {
    bool printable = true;
    for(unsigned int i=0; i<password.length(); i++)
    {
      if((password[i] < 0x20) || (password[i] > 0x7E))
      {
        printable = false;
        break;
      }
    }
    if(printable)
      ok = verifyPassword(password, commandMode.webPasswordSalt, commandMode.webPasswordHash);
  }
  zwebZeroString(password);
  if(!ok)
  {
    loginFailures++;
    bool locked = false;
    if(loginFailures >= 5)
    {
      loginLockedUntil = now + 30000UL;
      if(loginLockedUntil == 0)
        loginLockedUntil = 1;
      loginFailures = 0;
      locked = true;
    }
    ZWebFormErrors errors;
    if(locked)
      errors.add("password", "Too many failed attempts. Try again in 30 seconds.");
    else
      errors.add("password", "Invalid password.");
    renderLoginPage(wc, session, "", false, errors, locked ? 429 : 401, now);
    return;
  }
  loginFailures = 0;
  loginLockedUntil = 0;
  char tokenBuf[33];
  char csrfBuf[33];
  zwebRandomHex(tokenBuf, 16);
  zwebRandomHex(csrfBuf, 16);
  session->token = tokenBuf;
  session->csrf = csrfBuf;
  session->authenticated = true;
  session->lastSeen = now;
  session->flash = "Signed in.";
  session->flashError = false;
  memset(tokenBuf, 0, sizeof(tokenBuf));
  memset(csrfBuf, 0, sizeof(csrfBuf));
  setSessionCookie(wc, session->token);
  sendRedirect(wc, "/");
}

void ZWebServer::handleLogoutPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &form, unsigned long now)
{
  (void)form;
  (void)now;
  if(session != null)
    clearSession(*session);
  setClearSessionCookie(wc);
  sendRedirect(wc, "/login");
}

void ZWebServer::handlePhonebookListGet(ZWebClient &wc, ZWebSession *session)
{
  String body;
  appendPageStart(body, "Phonebook", session, true);
  const char *crumbs[] = { "Status", "Phonebook" };
  const char *hrefs[] = { "/", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 2);
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  appendFlash(body, flash, flashError);
  body += "<h1>Phonebook</h1>\n<p><a class=\"button\" href=\"/phonebook/new\">Add entry</a></p>\n";
  if(phonebook == null)
  {
    body += "<p>No phonebook entries.</p>\n";
  }
  else
  {
    body += "<div class=\"table-wrap\"><table>\n<thead><tr><th scope=\"col\">Number</th><th scope=\"col\">Address</th><th scope=\"col\">Options</th><th scope=\"col\">Notes</th><th scope=\"col\">Actions</th></tr></thead>\n<tbody>\n";
    PhoneBookEntry *p = phonebook;
    while(p != null)
    {
      String numStr = String(p->number);
      body += "<tr><td>";
      body += numStr;
      body += "</td><td>";
      body += htmlEscape(String((p->address != null) ? p->address : ""));
      body += "</td><td>";
      body += htmlEscape(String((p->modifiers != null) ? p->modifiers : ""));
      body += "</td><td>";
      body += htmlEscape(String((p->notes != null) ? p->notes : ""));
      body += "</td><td><a href=\"/phonebook/edit/";
      body += numStr;
      body += "\">Edit</a> <a href=\"/phonebook/delete/";
      body += numStr;
      body += "\">Delete</a></td></tr>\n";
      if(body.length() > ZWEB_MAX_RESPONSE_BODY)
      {
        sendErrorPage(wc, session, 500, "Response too large", "The phonebook is too large to display in one page.");
        return;
      }
      p = p->next;
    }
    body += "</tbody>\n</table></div>\n";
  }
  appendPageEnd(body);
  sendHttpResponse(wc, 200, body, "text/html; charset=utf-8");
}

void ZWebServer::fillPhonebookFormFromRequest(const ZWebForm &req, ZWebPhonebookForm &form) const
{
  form.number = getFormString(req, "number");
  form.number.trim();
  form.address = getFormString(req, "address");
  form.notes = getFormString(req, "notes");
  form.petscii = formChecked(req, "petscii");
  form.telnet = formChecked(req, "telnet");
  form.echo = formChecked(req, "echo");
  form.secure = formChecked(req, "secure");
  form.flow = getFormString(req, "flow_control");
  form.flow.trim();
  form.flow.toLowerCase();
}

void ZWebServer::fillPhonebookFormFromEntry(const PhoneBookEntry *entry, ZWebPhonebookForm &form) const
{
  form.number = String(entry->number);
  form.address = (entry->address != null) ? entry->address : "";
  form.notes = (entry->notes != null) ? entry->notes : "";
  ConnSettings flags((entry->modifiers != null) ? entry->modifiers : "");
  form.petscii = flags.petscii;
  form.telnet = flags.telnet;
  form.echo = flags.echo;
  form.secure = flags.secure;
  if(flags.rtscts)
    form.flow = "rtscts";
  else if(flags.xonxoff)
    form.flow = "xonxoff";
  else
    form.flow = "disabled";
}

bool ZWebServer::validatePhonebookForm(ZWebPhonebookForm &form, bool editing, unsigned long fixedNumber, ZWebFormErrors &errors, unsigned long &numberOut, String &optionsOut) const
{
  bool ok = true;
  if(editing)
  {
    numberOut = fixedNumber;
    form.number = String(fixedNumber);
  }
  else
  {
    form.number.trim();
    if(form.number.length() == 0)
    {
      errors.add("number", "Enter a phonebook number.");
      ok = false;
    }
    else if(form.number.length() > 9)
    {
      errors.add("number", "The number must be 1 to 9 digits.");
      ok = false;
    }
    else if(!zwebIsDigits(form.number))
    {
      errors.add("number", "The number must contain digits only.");
      ok = false;
    }
    else
    {
      numberOut = strtoul(form.number.c_str(), null, 10);
      if(PhoneBookEntry::findPhonebookEntry(numberOut) != null)
      {
        errors.add("number", "That phonebook number already exists.");
        ok = false;
      }
    }
  }
  form.address.trim();
  if(form.address.length() == 0)
  {
    errors.add("address", "Enter a hostname and port.");
    ok = false;
  }
  else if(form.address.length() > 200)
  {
    errors.add("address", "The address must be 200 characters or fewer.");
    ok = false;
  }
  else
  {
    bool charsOk = true;
    for(unsigned int i=0; i<form.address.length(); i++)
    {
      if((form.address[i] < 0x20) || (form.address[i] == 0x7F))
      {
        charsOk = false;
        break;
      }
    }
    if(!charsOk)
    {
      errors.add("address", "The address contains invalid characters.");
      ok = false;
    }
    else
    if(!validateHostInfo((uint8_t *)form.address.c_str()))
    {
      errors.add("address", "Enter a valid address in the form hostname:port or user:pass@hostname:port.");
      ok = false;
    }
  }
  if(form.notes.length() > 200)
  {
    errors.add("notes", "Notes must be 200 characters or fewer.");
    ok = false;
  }
  else
  {
    bool charsOk = true;
    for(unsigned int i=0; i<form.notes.length(); i++)
    {
      if((form.notes[i] < 0x20) || (form.notes[i] == 0x7F))
      {
        charsOk = false;
        break;
      }
    }
    if(!charsOk)
    {
      errors.add("notes", "Notes cannot contain control characters.");
      ok = false;
    }
  }
  if((form.flow != "disabled") && (form.flow != "xonxoff") && (form.flow != "rtscts"))
  {
    errors.add("flow_control", "Select a valid flow control option.");
    ok = false;
  }
  ConnSettings flags((int)0);
  flags.petscii = form.petscii;
  flags.telnet = form.telnet;
  flags.echo = form.echo;
  flags.secure = form.secure;
  flags.xonxoff = (form.flow == "xonxoff");
  flags.rtscts = (form.flow == "rtscts");
  optionsOut = flags.getFlagString();
  return ok;
}

void ZWebServer::renderPhonebookForm(ZWebClient &wc, ZWebSession *session, bool editing, const ZWebPhonebookForm &form, const ZWebFormErrors &errors, const String &originalNumber, int status)
{
  String body;
  appendPageStart(body, editing ? "Edit phonebook entry" : "Add phonebook entry", session, true);
  const char *crumbs[] = { "Status", "Phonebook", editing ? "Edit entry" : "Add entry" };
  const char *hrefs[] = { "/", "/phonebook", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 3);
  body += "<h1>";
  body += editing ? "Edit phonebook entry" : "Add phonebook entry";
  body += "</h1>\n";
  appendErrorSummary(body, errors);
  body += "<form method=\"post\" action=\"";
  body += editing ? "/phonebook/edit" : "/phonebook/new";
  body += "\" id=\"phonebook-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n";
  if(editing)
  {
    body += "<input type=\"hidden\" name=\"original_number\" value=\"";
    body += htmlEscape(originalNumber);
    body += "\">\n<p class=\"static-value\">Number: ";
    body += htmlEscape(originalNumber);
    body += "</p>\n";
  }
  else
  {
    body += "<div class=\"form-group";
    if(hasFieldError(errors, "number"))
      body += " form-group-error";
    body += "\">\n<label for=\"number\">Phonebook number</label>\n<p class=\"hint\" id=\"number-hint\">1 to 9 digits. This number is dialed with ATD.</p>\n";
    if(hasFieldError(errors, "number"))
    {
      body += "<input type=\"text\" id=\"number\" name=\"number\" inputmode=\"numeric\" pattern=\"[0-9]{1,9}\" maxlength=\"9\" required value=\"";
      body += htmlEscape(form.number);
      body += "\" aria-invalid=\"true\" aria-describedby=\"number-hint number-error\">\n";
    }
    else
    {
      body += "<input type=\"text\" id=\"number\" name=\"number\" inputmode=\"numeric\" pattern=\"[0-9]{1,9}\" maxlength=\"9\" required value=\"";
      body += htmlEscape(form.number);
      body += "\" aria-describedby=\"number-hint\">\n";
    }
    appendFieldError(body, errors, "number", "number");
    body += "</div>\n";
  }
  body += "<div class=\"form-group";
  if(hasFieldError(errors, "address"))
    body += " form-group-error";
  body += "\">\n<label for=\"address\">Address</label>\n<p class=\"hint\" id=\"address-hint\">Use hostname:port, or user:pass@hostname:port for SSH.</p>\n";
  if(hasFieldError(errors, "address"))
  {
    body += "<input type=\"text\" id=\"address\" name=\"address\" required value=\"";
    body += htmlEscape(form.address);
    body += "\" aria-invalid=\"true\" aria-describedby=\"address-hint address-error\">\n";
  }
  else
  {
    body += "<input type=\"text\" id=\"address\" name=\"address\" required value=\"";
    body += htmlEscape(form.address);
    body += "\" aria-describedby=\"address-hint\">\n";
  }
  appendFieldError(body, errors, "address", "address");
  body += "</div>\n";

  body += "<fieldset>\n<legend>Connection options</legend>\n";
  body += "<div class=\"form-group\"><label class=\"checkbox-label\" for=\"petscii\"><input type=\"checkbox\" id=\"petscii\" name=\"petscii\" value=\"1\"";
  if(form.petscii)
    body += " checked";
  body += "> PETSCII translation</label>\n";
  body += "<label class=\"checkbox-label\" for=\"telnet\"><input type=\"checkbox\" id=\"telnet\" name=\"telnet\" value=\"1\"";
  if(form.telnet)
    body += " checked";
  body += "> Telnet translation</label>\n";
  body += "<label class=\"checkbox-label\" for=\"echo\"><input type=\"checkbox\" id=\"echo\" name=\"echo\" value=\"1\"";
  if(form.echo)
    body += " checked";
  body += "> Echo</label>\n";
  body += "<label class=\"checkbox-label\" for=\"secure\"><input type=\"checkbox\" id=\"secure\" name=\"secure\" value=\"1\"";
  if(form.secure)
    body += " checked";
  body += "> Secure (SSH/SSL)</label>\n</div>\n";
  body += "<div class=\"form-group";
  if(hasFieldError(errors, "flow_control"))
    body += " form-group-error";
  body += "\">\n<label for=\"flow_control\">Flow control</label>\n";
  body += "<select id=\"flow_control\" name=\"flow_control\"";
  if(hasFieldError(errors, "flow_control"))
    body += " aria-invalid=\"true\" aria-describedby=\"flow_control-error\"";
  body += ">\n";
  body += "<option value=\"disabled\"";
  if(form.flow == "disabled")
    body += " selected";
  body += ">Disabled</option>\n<option value=\"xonxoff\"";
  if(form.flow == "xonxoff")
    body += " selected";
  body += ">XON/XOFF</option>\n<option value=\"rtscts\"";
  if(form.flow == "rtscts")
    body += " selected";
  body += ">RTS/CTS</option>\n</select>\n";
  appendFieldError(body, errors, "flow_control", "flow_control");
  body += "</div>\n</fieldset>\n";

  body += "<div class=\"form-group";
  if(hasFieldError(errors, "notes"))
    body += " form-group-error";
  body += "\">\n<label for=\"notes\">Notes</label>\n<p class=\"hint\" id=\"notes-hint\">Optional, up to 200 characters.</p>\n";
  if(hasFieldError(errors, "notes"))
  {
    body += "<textarea id=\"notes\" name=\"notes\" maxlength=\"200\" aria-invalid=\"true\" aria-describedby=\"notes-hint notes-error\">";
    body += htmlEscape(form.notes);
    body += "</textarea>\n";
  }
  else
  {
    body += "<textarea id=\"notes\" name=\"notes\" maxlength=\"200\" aria-describedby=\"notes-hint\">";
    body += htmlEscape(form.notes);
    body += "</textarea>\n";
  }
  appendFieldError(body, errors, "notes", "notes");
  body += "</div>\n";
  body += "<div class=\"actions\"><button type=\"submit\" class=\"button\">";
  body += editing ? "Save changes" : "Add entry";
  body += "</button> <a class=\"button button-secondary\" href=\"/phonebook\">Cancel</a></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::renderPhonebookDelete(ZWebClient &wc, ZWebSession *session, const PhoneBookEntry *entry, const ZWebFormErrors &errors, int status)
{
  String body;
  appendPageStart(body, "Delete phonebook entry", session, true);
  const char *crumbs[] = { "Status", "Phonebook", "Delete entry" };
  const char *hrefs[] = { "/", "/phonebook", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 3);
  body += "<h1>Delete phonebook entry</h1>\n";
  appendErrorSummary(body, errors);
  String numStr = String(entry->number);
  body += "<div class=\"warning-text\"><strong>Confirmation required</strong>Delete phonebook entry ";
  body += htmlEscape(numStr);
  body += " (";
  body += htmlEscape(String((entry->address != null) ? entry->address : ""));
  body += ")? This action cannot be undone.</div>\n";
  body += "<form method=\"post\" action=\"/phonebook/delete\" id=\"phonebook-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n<input type=\"hidden\" name=\"number\" value=\"";
  body += htmlEscape(numStr);
  body += "\">\n<div class=\"actions\"><button type=\"submit\" class=\"button button-danger\">Delete entry</button> <a class=\"button button-secondary\" href=\"/phonebook\">Cancel</a></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handlePhonebookNewGet(ZWebClient &wc, ZWebSession *session)
{
  ZWebPhonebookForm form;
  form.number = "";
  form.address = "";
  form.notes = "";
  ConnSettings flags(commandMode.getConfigFlagBitmap() & (~FLAG_ECHO));
  form.petscii = flags.petscii;
  form.telnet = flags.telnet;
  form.echo = flags.echo;
  form.secure = flags.secure;
  form.flow = flags.rtscts ? "rtscts" : (flags.xonxoff ? "xonxoff" : "disabled");
  ZWebFormErrors noErrors;
  renderPhonebookForm(wc, session, false, form, noErrors, "", 200);
}

void ZWebServer::handlePhonebookNewPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  ZWebPhonebookForm form;
  fillPhonebookFormFromRequest(req, form);
  ZWebFormErrors errors;
  unsigned long numberOut = 0;
  String optionsOut = "";
  if(!validatePhonebookForm(form, false, 0, errors, numberOut, optionsOut))
  {
    renderPhonebookForm(wc, session, false, form, errors, "", 400);
    return;
  }
  PhoneBookEntry *entry = new PhoneBookEntry(numberOut, form.address.c_str(), optionsOut.c_str(), form.notes.c_str());
  (void)entry;
  if(!PhoneBookEntry::savePhonebook())
  {
    PhoneBookEntry::loadPhonebook();
    if(session != null)
    {
      session->flash = "Phonebook entry could not be saved.";
      session->flashError = true;
    }
    sendRedirect(wc, "/phonebook");
    return;
  }
  if(session != null)
  {
    session->flash = "Phonebook entry added.";
    session->flashError = false;
  }
  sendRedirect(wc, "/phonebook");
}

void ZWebServer::handlePhonebookEditGet(ZWebClient &wc, ZWebSession *session, const String &numberStr)
{
  String num = numberStr;
  num.trim();
  if((num.length() < 1) || (num.length() > 9) || !zwebIsDigits(num))
  {
    sendErrorPage(wc, session, 400, "Invalid phonebook number", "The phonebook number must be 1 to 9 digits.");
    return;
  }
  unsigned long number = strtoul(num.c_str(), null, 10);
  PhoneBookEntry *entry = PhoneBookEntry::findPhonebookEntry(number);
  if(entry == null)
  {
    sendErrorPage(wc, session, 404, "Phonebook entry not found", "That phonebook entry does not exist.");
    return;
  }
  ZWebPhonebookForm form;
  fillPhonebookFormFromEntry(entry, form);
  ZWebFormErrors noErrors;
  renderPhonebookForm(wc, session, true, form, noErrors, String(entry->number), 200);
}

void ZWebServer::handlePhonebookEditPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  String original = getFormString(req, "original_number");
  if(original.length() == 0)
    original = getFormString(req, "number");
  original.trim();
  if((original.length() < 1) || (original.length() > 9) || !zwebIsDigits(original))
  {
    sendErrorPage(wc, session, 400, "Invalid phonebook number", "The phonebook number must be 1 to 9 digits.");
    return;
  }
  unsigned long number = strtoul(original.c_str(), null, 10);
  PhoneBookEntry *oldEntry = PhoneBookEntry::findPhonebookEntry(number);
  if(oldEntry == null)
  {
    sendErrorPage(wc, session, 404, "Phonebook entry not found", "That phonebook entry does not exist.");
    return;
  }
  ZWebPhonebookForm form;
  fillPhonebookFormFromRequest(req, form);
  form.number = String(number);
  ZWebFormErrors errors;
  unsigned long numberOut = number;
  String optionsOut = "";
  if(!validatePhonebookForm(form, true, number, errors, numberOut, optionsOut))
  {
    renderPhonebookForm(wc, session, true, form, errors, String(number), 400);
    return;
  }
  delete oldEntry;
  PhoneBookEntry *newEntry = new PhoneBookEntry(number, form.address.c_str(), optionsOut.c_str(), form.notes.c_str());
  (void)newEntry;
  if(!PhoneBookEntry::savePhonebook())
  {
    PhoneBookEntry::loadPhonebook();
    if(session != null)
    {
      session->flash = "Phonebook entry could not be saved.";
      session->flashError = true;
    }
    sendRedirect(wc, "/phonebook");
    return;
  }
  if(session != null)
  {
    session->flash = "Phonebook entry updated.";
    session->flashError = false;
  }
  sendRedirect(wc, "/phonebook");
}

void ZWebServer::handlePhonebookDeleteGet(ZWebClient &wc, ZWebSession *session, const String &numberStr)
{
  String num = numberStr;
  num.trim();
  if((num.length() < 1) || (num.length() > 9) || !zwebIsDigits(num))
  {
    sendErrorPage(wc, session, 400, "Invalid phonebook number", "The phonebook number must be 1 to 9 digits.");
    return;
  }
  unsigned long number = strtoul(num.c_str(), null, 10);
  PhoneBookEntry *entry = PhoneBookEntry::findPhonebookEntry(number);
  if(entry == null)
  {
    sendErrorPage(wc, session, 404, "Phonebook entry not found", "That phonebook entry does not exist.");
    return;
  }
  ZWebFormErrors noErrors;
  renderPhonebookDelete(wc, session, entry, noErrors, 200);
}

void ZWebServer::handlePhonebookDeletePost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  String original = getFormString(req, "number");
  if(original.length() == 0)
    original = getFormString(req, "original_number");
  original.trim();
  if((original.length() < 1) || (original.length() > 9) || !zwebIsDigits(original))
  {
    sendErrorPage(wc, session, 400, "Invalid phonebook number", "The phonebook number must be 1 to 9 digits.");
    return;
  }
  unsigned long number = strtoul(original.c_str(), null, 10);
  PhoneBookEntry *entry = PhoneBookEntry::findPhonebookEntry(number);
  if(entry == null)
  {
    sendErrorPage(wc, session, 404, "Phonebook entry not found", "That phonebook entry does not exist.");
    return;
  }
  delete entry;
  if(!PhoneBookEntry::savePhonebook())
  {
    PhoneBookEntry::loadPhonebook();
    if(session != null)
    {
      session->flash = "Phonebook entry could not be deleted.";
      session->flashError = true;
    }
    sendRedirect(wc, "/phonebook");
    return;
  }
  if(session != null)
  {
    session->flash = "Phonebook entry deleted.";
    session->flashError = false;
  }
  sendRedirect(wc, "/phonebook");
}

void ZWebServer::fillConfigFormFromCurrent(ZWebConfigForm &form)
{
  form.wifiSSID = wifiSSI;
  form.wifiPassword = "";
  form.useDHCP = ((staticIP == null) && (staticDNS == null) && (staticGW == null) && (staticSN == null));
  ConnSettings::IPtoStr(staticIP, form.staticIP);
  ConnSettings::IPtoStr(staticDNS, form.staticDNS);
  ConnSettings::IPtoStr(staticGW, form.staticGW);
  ConnSettings::IPtoStr(staticSN, form.staticSN);
  form.hostname = hostname;
  form.baudRate = String(baudRate);
  switch(commandMode.serial.getFlowControlType())
  {
    case FCT_NORMAL:
      form.flowControl = "xonxoff";
      break;
    case FCT_RTSCTS:
      form.flowControl = "rtscts";
      break;
    case FCT_AUTOOFF:
      form.flowControl = "autooff";
      break;
    case FCT_MANUAL:
      form.flowControl = "manual";
      break;
    default:
      form.flowControl = "disabled";
      break;
  }
  form.echo = commandMode.doEcho;
  form.petscii = commandMode.serial.isPetsciiMode();
  if(commandMode.EOLN == commandMode.CR)
    form.eol = "cr";
  else
  if(commandMode.EOLN == commandMode.LFCR)
    form.eol = "lfcr";
  else
  if(commandMode.EOLN == commandMode.LF)
    form.eol = "lf";
  else
    form.eol = "crlf";
  form.suppressResponses = commandMode.suppressResponses;
  form.numericResponses = commandMode.numericResponses;
  form.longResponses = commandMode.longResponses;
  form.s0Rings = String((unsigned int)(uint8_t)commandMode.ringCounter);
  form.autoStream = commandMode.autoStreamMode;
  form.preserveListeners = commandMode.preserveListeners;
  form.telnet = commandMode.telnetSupport;
  switch(streamMode.getHangupType())
  {
    case HANGUP_PPPHARD:
      form.hangup = "ppp_hard";
      break;
    case HANGUP_DTR:
      form.hangup = "dtr";
      break;
    case HANGUP_PDP:
      form.hangup = "pdp";
      break;
    default:
      form.hangup = "none";
      break;
  }
  form.busyMsg = busyMsg;
  form.termType = termType;
  form.printerSpec = String(printMode.getLastPrinterSpec());
  form.displayEnabled = zdisplayIsEnabled();
  form.clockEnabled = !zclock.isDisabled();
  form.timezone = zclock.getTimeZoneName();
  form.timeFormat = zclock.getFormat();
  form.ntpHost = zclock.getNtpServerHost();
  form.webPort = String(commandMode.webServerPort);
}

void ZWebServer::fillConfigFormFromRequest(const ZWebForm &req, ZWebConfigForm &form)
{
  form.wifiSSID = getFormString(req, "wifi_ssid");
  form.wifiPassword = getFormString(req, "wifi_password");
  form.useDHCP = formChecked(req, "use_dhcp");
  form.staticIP = getFormString(req, "static_ip");
  form.staticDNS = getFormString(req, "static_dns");
  form.staticGW = getFormString(req, "static_gw");
  form.staticSN = getFormString(req, "static_subnet");
  form.hostname = getFormString(req, "hostname");
  form.baudRate = getFormString(req, "baud_rate");
  form.flowControl = getFormString(req, "flow_control");
  form.flowControl.trim();
  form.flowControl.toLowerCase();
  form.echo = formChecked(req, "echo");
  form.petscii = formChecked(req, "petscii");
  form.eol = getFormString(req, "eol");
  form.eol.trim();
  form.eol.toLowerCase();
  form.suppressResponses = formChecked(req, "suppress_responses");
  form.numericResponses = formChecked(req, "numeric_responses");
  form.longResponses = formChecked(req, "long_responses");
  form.s0Rings = getFormString(req, "s0_ring");
  form.autoStream = formChecked(req, "auto_stream");
  form.preserveListeners = formChecked(req, "preserve_listeners");
  form.telnet = formChecked(req, "telnet");
  form.hangup = getFormString(req, "hangup");
  form.hangup.trim();
  form.hangup.toLowerCase();
  form.busyMsg = getFormString(req, "busy_msg");
  form.termType = getFormString(req, "term_type");
  form.printerSpec = getFormString(req, "printer_spec");
  form.displayEnabled = formChecked(req, "display_enabled");
  form.clockEnabled = formChecked(req, "clock_enabled");
  form.timezone = getFormString(req, "timezone");
  form.timeFormat = getFormString(req, "time_format");
  form.ntpHost = getFormString(req, "ntp_host");
  form.webPort = getFormString(req, "web_port");
}

bool ZWebServer::validateConfigForm(ZWebConfigForm &form, ZWebFormErrors &errors)
{
  bool ok = true;
  if(form.wifiSSID.length() == 0)
  {
    errors.add("wifi_ssid", "Enter a Wi-Fi network name.");
    ok = false;
  }
  else
  if(form.wifiSSID.length() > 64)
  {
    errors.add("wifi_ssid", "The Wi-Fi network name must be 64 characters or fewer.");
    ok = false;
  }
  else
  {
    for(unsigned int i=0; i<form.wifiSSID.length(); i++)
    {
      if(((uint8_t)form.wifiSSID[i] < 0x20) || (form.wifiSSID[i] == 0x7F))
      {
        errors.add("wifi_ssid", "The Wi-Fi network name contains invalid characters.");
        ok = false;
        break;
      }
    }
  }
  if(form.wifiPassword.length() > 0)
  {
    if(form.wifiPassword.length() > 64)
    {
      errors.add("wifi_password", "The Wi-Fi password must be 64 characters or fewer.");
      ok = false;
    }
    else
    {
      for(unsigned int i=0; i<form.wifiPassword.length(); i++)
      {
        if((form.wifiPassword[i] < 0x20) || (form.wifiPassword[i] > 0x7E))
        {
          errors.add("wifi_password", "The Wi-Fi password must use printable ASCII characters.");
          ok = false;
          break;
        }
      }
    }
  }
  if(!form.useDHCP)
  {
    form.staticIP.trim();
    form.staticDNS.trim();
    form.staticGW.trim();
    form.staticSN.trim();
    IPAddress tmp;
    if(form.staticIP.length() == 0)
    {
      errors.add("static_ip", "Enter a static IP address.");
      ok = false;
    }
    else
    if(!zwebParseIPAddr(form.staticIP, tmp))
    {
      errors.add("static_ip", "Enter a valid IPv4 address.");
      ok = false;
    }
    if(form.staticDNS.length() == 0)
    {
      errors.add("static_dns", "Enter a DNS server address.");
      ok = false;
    }
    else
    if(!zwebParseIPAddr(form.staticDNS, tmp))
    {
      errors.add("static_dns", "Enter a valid IPv4 address.");
      ok = false;
    }
    if(form.staticGW.length() == 0)
    {
      errors.add("static_gw", "Enter a gateway address.");
      ok = false;
    }
    else
    if(!zwebParseIPAddr(form.staticGW, tmp))
    {
      errors.add("static_gw", "Enter a valid IPv4 address.");
      ok = false;
    }
    if(form.staticSN.length() == 0)
    {
      errors.add("static_subnet", "Enter a subnet mask.");
      ok = false;
    }
    else
    if(!zwebParseIPAddr(form.staticSN, tmp))
    {
      errors.add("static_subnet", "Enter a valid IPv4 address.");
      ok = false;
    }
  }
  form.hostname.trim();
  form.hostname.replace(',', '.');
  if(form.hostname.length() > 64)
  {
    errors.add("hostname", "The hostname must be 64 characters or fewer.");
    ok = false;
  }
  else
  {
    for(unsigned int i=0; i<form.hostname.length(); i++)
    {
      if((form.hostname[i] <= 0x20) || (form.hostname[i] >= 0x7F))
      {
        errors.add("hostname", "The hostname cannot contain spaces or control characters.");
        ok = false;
        break;
      }
    }
  }
  form.baudRate.trim();
  if(!zwebIsDigits(form.baudRate) || (form.baudRate.length() > 7))
  {
    errors.add("baud_rate", "Enter a baud rate between 300 and 1000000.");
    ok = false;
  }
  else
  {
    long b = atol(form.baudRate.c_str());
    if((b < 300) || (b > 1000000))
    {
      errors.add("baud_rate", "Enter a baud rate between 300 and 1000000.");
      ok = false;
    }
  }
  if((form.flowControl != "disabled") && (form.flowControl != "xonxoff") &&
     (form.flowControl != "rtscts") && (form.flowControl != "autooff") &&
     (form.flowControl != "manual"))
  {
    errors.add("flow_control", "Select a valid flow control option.");
    ok = false;
  }
  if((form.eol != "cr") && (form.eol != "crlf") && (form.eol != "lfcr") && (form.eol != "lf"))
  {
    errors.add("eol", "Select a valid end-of-line setting.");
    ok = false;
  }
  form.s0Rings.trim();
  if(!zwebIsDigits(form.s0Rings) || (form.s0Rings.length() > 3) || (atol(form.s0Rings.c_str()) > 255))
  {
    errors.add("s0_ring", "Enter a ring counter from 0 to 255.");
    ok = false;
  }
  if((form.hangup != "none") && (form.hangup != "ppp_hard") && (form.hangup != "dtr") && (form.hangup != "pdp"))
  {
    errors.add("hangup", "Select a valid hangup option.");
    ok = false;
  }
  {
    String bm = form.busyMsg;
    bm.replace("\r\n", "\n");
    bm.replace("\r", "\n");
    bool charsOk = true;
    for(unsigned int i=0; i<bm.length(); i++)
    {
      if((bm[i] != '\n') && ((bm[i] < 0x20) || (bm[i] > 0x7E)))
      {
        charsOk = false;
        break;
      }
    }
    if(!charsOk)
    {
      errors.add("busy_msg", "The busy message contains invalid control characters.");
      ok = false;
    }
    else
    {
      bm.replace("\n", "\r\n");
      if(bm.length() > 250)
      {
        errors.add("busy_msg", "The busy message must be 250 characters or fewer.");
        ok = false;
      }
    }
    form.busyMsg = bm;
  }
  form.termType.trim();
  if(form.termType.length() == 0)
  {
    errors.add("term_type", "Enter a terminal type.");
    ok = false;
  }
  else
  if(form.termType.length() > 64)
  {
    errors.add("term_type", "The terminal type must be 64 characters or fewer.");
    ok = false;
  }
  else
  {
    for(unsigned int i=0; i<form.termType.length(); i++)
    {
      if((form.termType[i] < 0x20) || (form.termType[i] > 0x7E))
      {
        errors.add("term_type", "The terminal type must use printable ASCII characters.");
        ok = false;
        break;
      }
    }
  }
  form.printerSpec.trim();
  if(form.printerSpec.length() > 0)
  {
    bool charsOk = (form.printerSpec.length() <= 200);
    for(unsigned int i=0; charsOk && (i<form.printerSpec.length()); i++)
    {
      if((form.printerSpec[i] < 0x20) || (form.printerSpec[i] > 0x7E))
        charsOk = false;
    }
    if(!charsOk)
    {
      errors.add("printer_spec", "The printer spec must be 200 printable characters or fewer.");
      ok = false;
    }
    else
    if(!printMode.testPrinterSpec(form.printerSpec.c_str(), form.printerSpec.length(), false))
    {
      errors.add("printer_spec", "Enter a valid printer spec such as A:host:port/path.");
      ok = false;
    }
  }
  if(form.clockEnabled)
  {
    form.timezone.trim();
    form.timeFormat.trim();
    form.ntpHost.trim();
    if((form.timezone.length() > 0) && !zclock.isValidTimeZone(form.timezone))
    {
      errors.add("timezone", "Enter a valid timezone name such as UTC or EST.");
      ok = false;
    }
    if(form.timeFormat.length() > 64)
    {
      errors.add("time_format", "The time format must be 64 characters or fewer.");
      ok = false;
    }
    else
    {
      for(unsigned int i=0; i<form.timeFormat.length(); i++)
      {
        if((form.timeFormat[i] < 0x20) || (form.timeFormat[i] > 0x7E))
        {
          errors.add("time_format", "The time format must use printable ASCII characters.");
          ok = false;
          break;
        }
      }
    }
    if(form.ntpHost.length() > 128)
    {
      errors.add("ntp_host", "The NTP server must be 128 characters or fewer.");
      ok = false;
    }
    else
    {
      for(unsigned int i=0; i<form.ntpHost.length(); i++)
      {
        if((form.ntpHost[i] <= 0x20) || (form.ntpHost[i] >= 0x7F))
        {
          errors.add("ntp_host", "The NTP server cannot contain spaces or control characters.");
          ok = false;
          break;
        }
      }
    }
  }
  int newPort = 0;
  if(!parsePortString(form.webPort, newPort))
  {
    errors.add("web_port", "Enter a TCP port between 1 and 65535.");
    ok = false;
  }
  else
  if(WiFiServerNode::FindServer(newPort) != null)
  {
    errors.add("web_port", "That port is already used by a BBS listener.");
    ok = false;
  }
  else
    form.webPort = String(newPort);
  return ok;
}

void ZWebServer::captureConfigSnapshot(ZWebConfigSnapshot &snap)
{
  snap.wifiSSI = wifiSSI;
  snap.wifiPW = wifiPW;
  snap.hostname = hostname;
  snap.hasStaticIP = (staticIP != null);
  snap.hasStaticDNS = (staticDNS != null);
  snap.hasStaticGW = (staticGW != null);
  snap.hasStaticSN = (staticSN != null);
  if(snap.hasStaticIP)
    snap.ipStaticIP = *staticIP;
  if(snap.hasStaticDNS)
    snap.ipStaticDNS = *staticDNS;
  if(snap.hasStaticGW)
    snap.ipStaticGW = *staticGW;
  if(snap.hasStaticSN)
    snap.ipStaticSN = *staticSN;
  snap.baudRate = baudRate;
  snap.flowControl = (int)commandMode.serial.getFlowControlType();
  snap.petscii = commandMode.serial.isPetsciiMode();
  snap.doEcho = commandMode.doEcho;
  snap.eoln = commandMode.EOLN;
  snap.suppressResponses = commandMode.suppressResponses;
  snap.numericResponses = commandMode.numericResponses;
  snap.longResponses = commandMode.longResponses;
  snap.ringCounter = (int)(uint8_t)commandMode.ringCounter;
  snap.autoStreamMode = commandMode.autoStreamMode;
  snap.preserveListeners = commandMode.preserveListeners;
  snap.telnetSupport = commandMode.telnetSupport;
  snap.hangupType = (int)streamMode.getHangupType();
  snap.busyMsg = busyMsg;
  snap.termType = termType;
  snap.printerSpec = String(printMode.getLastPrinterSpec());
  snap.displayEnabled = zdisplayIsEnabled();
  snap.clockDisabled = zclock.isDisabled();
  snap.timeZoneCode = zclock.getTimeZoneCode();
  snap.timeFormat = zclock.getFormat();
  snap.ntpHost = zclock.getNtpServerHost();
  snap.webServerPort = commandMode.webServerPort;
  snap.packetXOn = commandMode.packetXOn;
}

void ZWebServer::restoreConfigSnapshot(const ZWebConfigSnapshot &snap)
{
  wifiSSI = snap.wifiSSI;
  wifiPW = snap.wifiPW;
  hostname = snap.hostname;
  setNewStaticIPs(
      snap.hasStaticIP ? new IPAddress(snap.ipStaticIP) : null,
      snap.hasStaticDNS ? new IPAddress(snap.ipStaticDNS) : null,
      snap.hasStaticGW ? new IPAddress(snap.ipStaticGW) : null,
      snap.hasStaticSN ? new IPAddress(snap.ipStaticSN) : null);
  if(baudRate != snap.baudRate)
  {
    baudRate = snap.baudRate;
    changeBaudRate(baudRate);
  }
  commandMode.serial.setFlowControlType((FlowControlType)snap.flowControl);
  commandMode.serial.setXON(true);
  commandMode.serial.setPetsciiMode(snap.petscii);
  commandMode.packetXOn = snap.packetXOn;
  commandMode.doEcho = snap.doEcho;
  commandMode.EOLN = snap.eoln;
  commandMode.suppressResponses = snap.suppressResponses;
  commandMode.numericResponses = snap.numericResponses;
  commandMode.longResponses = snap.longResponses;
  commandMode.ringCounter = (char)snap.ringCounter;
  commandMode.autoStreamMode = snap.autoStreamMode;
  commandMode.preserveListeners = snap.preserveListeners;
  commandMode.telnetSupport = snap.telnetSupport;
  streamMode.setHangupType((HangupType)snap.hangupType);
  busyMsg = snap.busyMsg;
  termType = snap.termType;
  printMode.setLastPrinterSpec(snap.printerSpec.c_str());
  zdisplaySetEnabled(snap.displayEnabled);
  zclock.setDisabled(snap.clockDisabled);
  if((snap.timeZoneCode >= 0) && (snap.timeZoneCode < 243))
    zclock.setTimeZoneCode(snap.timeZoneCode);
  zclock.setFormat(snap.timeFormat);
  zclock.setNtpServerHost(snap.ntpHost);
  if((!snap.clockDisabled) && (WiFi.status() == WL_CONNECTED))
    zclock.forceUpdate();
  commandMode.webServerPort = snap.webServerPort;
  commandMode.updateAutoAnswer();
}

bool ZWebServer::applyConfigForm(ZWebConfigForm &form, bool &networkChanged, bool &webPortChanged, bool &preserveChanged)
{
  networkChanged = false;
  webPortChanged = false;
  preserveChanged = false;
  ZWebConfigSnapshot snap;
  captureConfigSnapshot(snap);

  String newPassword = (form.wifiPassword.length() > 0) ? form.wifiPassword : wifiPW;
  bool newHasStatic = !form.useDHCP;
  IPAddress newIP;
  IPAddress newDNS;
  IPAddress newGW;
  IPAddress newSN;
  if(newHasStatic)
  {
    if(!zwebParseIPAddr(form.staticIP, newIP) ||
       !zwebParseIPAddr(form.staticDNS, newDNS) ||
       !zwebParseIPAddr(form.staticGW, newGW) ||
       !zwebParseIPAddr(form.staticSN, newSN))
    {
      zwebZeroString(newPassword);
      return false;
    }
  }
  bool oldHasStatic = (staticIP != null) || (staticDNS != null) || (staticGW != null) || (staticSN != null);
  bool staticChanged = (newHasStatic != oldHasStatic);
  if(!staticChanged && newHasStatic)
  {
    if((staticIP == null) || (*staticIP != newIP) ||
       (staticDNS == null) || (*staticDNS != newDNS) ||
       (staticGW == null) || (*staticGW != newGW) ||
       (staticSN == null) || (*staticSN != newSN))
      staticChanged = true;
  }
  networkChanged = (wifiSSI != form.wifiSSID) ||
                   (wifiPW != newPassword) ||
                   (hostname != form.hostname) ||
                   staticChanged;

  wifiSSI = form.wifiSSID;
  wifiPW = newPassword;
  hostname = form.hostname;
  if(newHasStatic)
  {
    setNewStaticIPs(new IPAddress(newIP), new IPAddress(newDNS), new IPAddress(newGW), new IPAddress(newSN));
  }
  else
    setNewStaticIPs(null, null, null, null);
  zwebZeroString(newPassword);
  zwebZeroString(form.wifiPassword);

  int newBaud = atoi(form.baudRate.c_str());
  if(newBaud != baudRate)
  {
    baudRate = newBaud;
    changeBaudRate(baudRate);
  }
  FlowControlType fct = FCT_DISABLED;
  if(form.flowControl == "xonxoff")
    fct = FCT_NORMAL;
  else if(form.flowControl == "rtscts")
    fct = FCT_RTSCTS;
  else if(form.flowControl == "autooff")
    fct = FCT_AUTOOFF;
  else if(form.flowControl == "manual")
    fct = FCT_MANUAL;
  commandMode.serial.setFlowControlType(fct);
  commandMode.serial.setXON(true);
#if INCLUDE_CMDRX16
  commandMode.packetXOn = false;
#else
  commandMode.packetXOn = true;
#endif
  if(fct == FCT_MANUAL)
    commandMode.packetXOn = false;
  commandMode.doEcho = form.echo;
  commandMode.serial.setPetsciiMode(form.petscii);
  if(form.eol == "cr")
    commandMode.EOLN = commandMode.CR;
  else
  if(form.eol == "lfcr")
    commandMode.EOLN = commandMode.LFCR;
  else
  if(form.eol == "lf")
    commandMode.EOLN = commandMode.LF;
  else
    commandMode.EOLN = commandMode.CRLF;
  commandMode.suppressResponses = form.suppressResponses;
  commandMode.numericResponses = form.numericResponses;
  commandMode.longResponses = form.longResponses;

  commandMode.ringCounter = (char)atoi(form.s0Rings.c_str());
  commandMode.autoStreamMode = form.autoStream;
  commandMode.preserveListeners = form.preserveListeners;
  commandMode.telnetSupport = form.telnet;
  if(form.hangup == "ppp_hard")
    streamMode.setHangupType(HANGUP_PPPHARD);
  else
  if(form.hangup == "dtr")
    streamMode.setHangupType(HANGUP_DTR);
  else
  if(form.hangup == "pdp")
    streamMode.setHangupType(HANGUP_PDP);
  else
    streamMode.setHangupType(HANGUP_NONE);
  busyMsg = form.busyMsg;
  termType = form.termType;
  printMode.setLastPrinterSpec(form.printerSpec.c_str());
  zdisplaySetEnabled(form.displayEnabled);
  preserveChanged = (snap.preserveListeners != commandMode.preserveListeners);
  commandMode.updateAutoAnswer();

  if(form.clockEnabled)
  {
    zclock.setDisabled(false);
    if(form.timezone.length() > 0)
      zclock.setTimeZone(form.timezone);
    if(form.timeFormat.length() > 0)
      zclock.setFormat(form.timeFormat);
    if(form.ntpHost.length() > 0)
      zclock.setNtpServerHost(form.ntpHost);
    if(WiFi.status() == WL_CONNECTED)
      zclock.forceUpdate();
  }
  else
  {
    zclock.setDisabled(true);
  }

  int newWebPort = 0;
  parsePortString(form.webPort, newWebPort);
  commandMode.webServerPort = newWebPort;
  webPortChanged = (newWebPort != snap.webServerPort);

  if(!commandMode.reSaveConfig(3))
  {
    restoreConfigSnapshot(snap);
    commandMode.reSaveConfig(1);
    zwebZeroString(form.wifiPassword);
    return false;
  }
  if(preserveChanged)
  {
    if(commandMode.preserveListeners)
      WiFiServerNode::SaveWiFiServers();
    else
      SPIFFS.remove("/zlisteners.txt");
  }
  return true;
}

void ZWebServer::renderConfigPage(ZWebClient &wc, ZWebSession *session, const ZWebConfigForm &form, const ZWebFormErrors &errors, int status)
{
  String body;
  appendPageStart(body, "Configuration", session, true);
  const char *crumbs[] = { "Status", "Configuration" };
  const char *hrefs[] = { "/", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 2);
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  appendFlash(body, flash, flashError);
  body += "<h1>Configuration</h1>\n";
  appendErrorSummary(body, errors);
  auto groupOpen = [&body, &errors, this](const char *id)
  {
    body += "<div class=\"form-group";
    if(hasFieldError(errors, id))
      body += " form-group-error";
    body += "\">\n";
  };
  auto ariaAttrs = [&errors, this](const char *id, bool hasHint) -> String
  {
    String res = "";
    bool err = hasFieldError(errors, id);
    String ids = "";
    if(hasHint)
    {
      ids = id;
      ids += "-hint";
    }
    if(err)
    {
      if(ids.length() > 0)
        ids += " ";
      ids += id;
      ids += "-error";
    }
    if(ids.length() > 0)
    {
      res += " aria-describedby=\"";
      res += ids;
      res += "\"";
    }
    if(err)
      res += " aria-invalid=\"true\"";
    return res;
  };
  body += "<form method=\"post\" action=\"/config\" id=\"config-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n";

  body += "<fieldset>\n<legend>Network</legend>\n";
  groupOpen("wifi_ssid");
  body += "<label for=\"wifi_ssid\">Wi-Fi SSID</label>\n";
  body += "<input type=\"text\" id=\"wifi_ssid\" name=\"wifi_ssid\" value=\"";
  body += htmlEscape(form.wifiSSID);
  body += "\"";
  body += ariaAttrs("wifi_ssid", false);
  body += ">\n";
  appendFieldError(body, errors, "wifi_ssid", "wifi_ssid");
  body += "</div>\n";

  groupOpen("wifi_password");
  body += "<label for=\"wifi_password\">Wi-Fi password</label>\n";
  body += "<p class=\"hint\" id=\"wifi_password-hint\">Leave blank to keep the current password. The current password is never displayed.</p>\n";
  body += "<input type=\"password\" id=\"wifi_password\" name=\"wifi_password\" autocomplete=\"new-password\"";
  body += ariaAttrs("wifi_password", true);
  body += ">\n";
  appendFieldError(body, errors, "wifi_password", "wifi_password");
  body += "</div>\n";

  groupOpen("use_dhcp");
  body += "<label class=\"checkbox-label\" for=\"use_dhcp\"><input type=\"checkbox\" id=\"use_dhcp\" name=\"use_dhcp\" value=\"1\"";
  if(form.useDHCP)
    body += " checked";
  body += "> Use DHCP (automatic IP address)</label>\n";
  body += "<p class=\"hint\" id=\"use_dhcp-hint\">Uncheck to configure a static IP address.</p>\n</div>\n";

  groupOpen("static_ip");
  body += "<label for=\"static_ip\">Static IP address</label>\n<p class=\"hint\" id=\"static_ip-hint\">Required when DHCP is not used.</p>\n";
  body += "<input type=\"text\" id=\"static_ip\" name=\"static_ip\" value=\"";
  body += htmlEscape(form.staticIP);
  body += "\"";
  body += ariaAttrs("static_ip", true);
  body += ">\n";
  appendFieldError(body, errors, "static_ip", "static_ip");
  body += "</div>\n";

  groupOpen("static_subnet");
  body += "<label for=\"static_subnet\">Subnet mask</label>\n";
  body += "<input type=\"text\" id=\"static_subnet\" name=\"static_subnet\" value=\"";
  body += htmlEscape(form.staticSN);
  body += "\"";
  body += ariaAttrs("static_subnet", false);
  body += ">\n";
  appendFieldError(body, errors, "static_subnet", "static_subnet");
  body += "</div>\n";

  groupOpen("static_gw");
  body += "<label for=\"static_gw\">Gateway</label>\n";
  body += "<input type=\"text\" id=\"static_gw\" name=\"static_gw\" value=\"";
  body += htmlEscape(form.staticGW);
  body += "\"";
  body += ariaAttrs("static_gw", false);
  body += ">\n";
  appendFieldError(body, errors, "static_gw", "static_gw");
  body += "</div>\n";

  groupOpen("static_dns");
  body += "<label for=\"static_dns\">DNS server</label>\n";
  body += "<input type=\"text\" id=\"static_dns\" name=\"static_dns\" value=\"";
  body += htmlEscape(form.staticDNS);
  body += "\"";
  body += ariaAttrs("static_dns", false);
  body += ">\n";
  appendFieldError(body, errors, "static_dns", "static_dns");
  body += "</div>\n";

  groupOpen("hostname");
  body += "<label for=\"hostname\">Hostname</label>\n<p class=\"hint\" id=\"hostname-hint\">Optional network hostname. Commas are replaced with dots.</p>\n";
  body += "<input type=\"text\" id=\"hostname\" name=\"hostname\" value=\"";
  body += htmlEscape(form.hostname);
  body += "\"";
  body += ariaAttrs("hostname", true);
  body += ">\n";
  appendFieldError(body, errors, "hostname", "hostname");
  body += "</div>\n";
  body += "</fieldset>\n";

  body += "<fieldset>\n<legend>Serial</legend>\n";
  body += "<p class=\"hint\"><strong>Warning:</strong> Changing the baud rate can disconnect your serial terminal.</p>\n";
  groupOpen("baud_rate");
  body += "<label for=\"baud_rate\">Baud rate</label>\n<p class=\"hint\" id=\"baud_rate-hint\">300 to 1000000.</p>\n";
  body += "<input type=\"number\" id=\"baud_rate\" name=\"baud_rate\" min=\"300\" max=\"1000000\" step=\"1\" value=\"";
  body += htmlEscape(form.baudRate);
  body += "\"";
  body += ariaAttrs("baud_rate", true);
  body += ">\n";
  appendFieldError(body, errors, "baud_rate", "baud_rate");
  body += "</div>\n";

  groupOpen("flow_control");
  body += "<label for=\"flow_control\">Flow control</label>\n<select id=\"flow_control\" name=\"flow_control\"";
  if(hasFieldError(errors, "flow_control"))
    body += " aria-invalid=\"true\" aria-describedby=\"flow_control-error\"";
  body += ">\n";
  body += "<option value=\"disabled\"";
  if(form.flowControl == "disabled")
    body += " selected";
  body += ">Disabled</option>\n<option value=\"xonxoff\"";
  if(form.flowControl == "xonxoff")
    body += " selected";
  body += ">XON/XOFF</option>\n<option value=\"autooff\"";
  if(form.flowControl == "autooff")
    body += " selected";
  body += ">XON/XOFF (auto-off)</option>\n<option value=\"manual\"";
  if(form.flowControl == "manual")
    body += " selected";
  body += ">XON/XOFF (manual)</option>\n<option value=\"rtscts\"";
  if(form.flowControl == "rtscts")
    body += " selected";
  body += ">RTS/CTS</option>\n</select>\n";
  appendFieldError(body, errors, "flow_control", "flow_control");
  body += "</div>\n";

  groupOpen("echo");
  body += "<label class=\"checkbox-label\" for=\"echo\"><input type=\"checkbox\" id=\"echo\" name=\"echo\" value=\"1\"";
  if(form.echo)
    body += " checked";
  body += "> Echo keystrokes</label>\n</div>\n";

  groupOpen("petscii");
  body += "<label class=\"checkbox-label\" for=\"petscii\"><input type=\"checkbox\" id=\"petscii\" name=\"petscii\" value=\"1\"";
  if(form.petscii)
    body += " checked";
  body += "> PETSCII translation</label>\n</div>\n";

  groupOpen("eol");
  body += "<label for=\"eol\">End-of-line</label>\n<select id=\"eol\" name=\"eol\"";
  if(hasFieldError(errors, "eol"))
    body += " aria-invalid=\"true\" aria-describedby=\"eol-error\"";
  body += ">\n";
  body += "<option value=\"cr\"";
  if(form.eol == "cr")
    body += " selected";
  body += ">CR</option>\n<option value=\"crlf\"";
  if(form.eol == "crlf")
    body += " selected";
  body += ">CRLF</option>\n<option value=\"lfcr\"";
  if(form.eol == "lfcr")
    body += " selected";
  body += ">LFCR</option>\n<option value=\"lf\"";
  if(form.eol == "lf")
    body += " selected";
  body += ">LF</option>\n</select>\n";
  appendFieldError(body, errors, "eol", "eol");
  body += "</div>\n";

  groupOpen("suppress_responses");
  body += "<label class=\"checkbox-label\" for=\"suppress_responses\"><input type=\"checkbox\" id=\"suppress_responses\" name=\"suppress_responses\" value=\"1\"";
  if(form.suppressResponses)
    body += " checked";
  body += "> Quiet mode (suppress responses)</label>\n</div>\n";

  groupOpen("numeric_responses");
  body += "<label class=\"checkbox-label\" for=\"numeric_responses\"><input type=\"checkbox\" id=\"numeric_responses\" name=\"numeric_responses\" value=\"1\"";
  if(form.numericResponses)
    body += " checked";
  body += "> Numeric responses</label>\n</div>\n";

  groupOpen("long_responses");
  body += "<label class=\"checkbox-label\" for=\"long_responses\"><input type=\"checkbox\" id=\"long_responses\" name=\"long_responses\" value=\"1\"";
  if(form.longResponses)
    body += " checked";
  body += "> Long responses</label>\n</div>\n";
  body += "</fieldset>\n";

  body += "<fieldset>\n<legend>Modem behaviour</legend>\n";
  groupOpen("s0_ring");
  body += "<label for=\"s0_ring\">S0 ring counter</label>\n<p class=\"hint\" id=\"s0_ring-hint\">0 to 255. Zero disables auto-answer.</p>\n";
  body += "<input type=\"number\" id=\"s0_ring\" name=\"s0_ring\" min=\"0\" max=\"255\" step=\"1\" value=\"";
  body += htmlEscape(form.s0Rings);
  body += "\"";
  body += ariaAttrs("s0_ring", true);
  body += ">\n";
  appendFieldError(body, errors, "s0_ring", "s0_ring");
  body += "</div>\n";

  groupOpen("auto_stream");
  body += "<label class=\"checkbox-label\" for=\"auto_stream\"><input type=\"checkbox\" id=\"auto_stream\" name=\"auto_stream\" value=\"1\"";
  if(form.autoStream)
    body += " checked";
  body += "> S41 auto-stream mode</label>\n</div>\n";

  groupOpen("preserve_listeners");
  body += "<label class=\"checkbox-label\" for=\"preserve_listeners\"><input type=\"checkbox\" id=\"preserve_listeners\" name=\"preserve_listeners\" value=\"1\"";
  if(form.preserveListeners)
    body += " checked";
  body += "> S60 preserve BBS listeners</label>\n</div>\n";

  groupOpen("telnet");
  body += "<label class=\"checkbox-label\" for=\"telnet\"><input type=\"checkbox\" id=\"telnet\" name=\"telnet\" value=\"1\"";
  if(form.telnet)
    body += " checked";
  body += "> S62 telnet support</label>\n</div>\n";

  groupOpen("hangup");
  body += "<label for=\"hangup\">S63 hangup</label>\n<select id=\"hangup\" name=\"hangup\"";
  if(hasFieldError(errors, "hangup"))
    body += " aria-invalid=\"true\" aria-describedby=\"hangup-error\"";
  body += ">\n";
  body += "<option value=\"none\"";
  if(form.hangup == "none")
    body += " selected";
  body += ">None</option>\n<option value=\"ppp_hard\"";
  if(form.hangup == "ppp_hard")
    body += " selected";
  body += ">PPP hard</option>\n<option value=\"dtr\"";
  if(form.hangup == "dtr")
    body += " selected";
  body += ">DTR</option>\n<option value=\"pdp\"";
  if(form.hangup == "pdp")
    body += " selected";
  body += ">PDP</option>\n</select>\n";
  appendFieldError(body, errors, "hangup", "hangup");
  body += "</div>\n";

  groupOpen("busy_msg");
  body += "<label for=\"busy_msg\">Busy message</label>\n<p class=\"hint\" id=\"busy_msg-hint\">Up to 250 characters. Newlines are preserved.</p>\n";
  body += "<textarea id=\"busy_msg\" name=\"busy_msg\" aria-invalid=\"";
  body += hasFieldError(errors, "busy_msg") ? "true" : "false";
  body += "\" aria-describedby=\"busy_msg-hint";
  if(hasFieldError(errors, "busy_msg"))
    body += " busy_msg-error";
  body += "\">";
  body += htmlEscape(form.busyMsg);
  body += "</textarea>\n";
  appendFieldError(body, errors, "busy_msg", "busy_msg");
  body += "</div>\n";

  groupOpen("term_type");
  body += "<label for=\"term_type\">Terminal type</label>\n<p class=\"hint\" id=\"term_type-hint\">Up to 64 printable characters.</p>\n";
  body += "<input type=\"text\" id=\"term_type\" name=\"term_type\" value=\"";
  body += htmlEscape(form.termType);
  body += "\"";
  body += ariaAttrs("term_type", true);
  body += ">\n";
  appendFieldError(body, errors, "term_type", "term_type");
  body += "</div>\n";

  groupOpen("printer_spec");
  body += "<label for=\"printer_spec\">Printer spec</label>\n<p class=\"hint\" id=\"printer_spec-hint\">Optional. Format: A|P|R:&lt;host&gt;:&lt;port&gt;/&lt;path&gt;.</p>\n";
  body += "<input type=\"text\" id=\"printer_spec\" name=\"printer_spec\" value=\"";
  body += htmlEscape(form.printerSpec);
  body += "\"";
  body += ariaAttrs("printer_spec", true);
  body += ">\n";
  appendFieldError(body, errors, "printer_spec", "printer_spec");
  body += "</div>\n";

  groupOpen("display_enabled");
  body += "<label class=\"checkbox-label\" for=\"display_enabled\"><input type=\"checkbox\" id=\"display_enabled\" name=\"display_enabled\" value=\"1\"";
  if(form.displayEnabled)
    body += " checked";
  body += "> Display enabled</label>\n</div>\n";
  body += "</fieldset>\n";

  body += "<fieldset>\n<legend>Time</legend>\n";
  groupOpen("clock_enabled");
  body += "<label class=\"checkbox-label\" for=\"clock_enabled\"><input type=\"checkbox\" id=\"clock_enabled\" name=\"clock_enabled\" value=\"1\"";
  if(form.clockEnabled)
    body += " checked";
  body += "> NTP clock enabled</label>\n<p class=\"hint\" id=\"clock_enabled-hint\">When disabled, the timezone, format and NTP server fields are ignored.</p>\n</div>\n";

  groupOpen("timezone");
  body += "<label for=\"timezone\">Timezone</label>\n<p class=\"hint\" id=\"timezone-hint\">For example UTC, EST or GMT.</p>\n";
  body += "<input type=\"text\" id=\"timezone\" name=\"timezone\" value=\"";
  body += htmlEscape(form.timezone);
  body += "\"";
  body += ariaAttrs("timezone", true);
  body += ">\n";
  appendFieldError(body, errors, "timezone", "timezone");
  body += "</div>\n";

  groupOpen("time_format");
  body += "<label for=\"time_format\">Time format</label>\n<p class=\"hint\" id=\"time_format-hint\">Format tokens used by the modem clock.</p>\n";
  body += "<input type=\"text\" id=\"time_format\" name=\"time_format\" value=\"";
  body += htmlEscape(form.timeFormat);
  body += "\"";
  body += ariaAttrs("time_format", true);
  body += ">\n";
  appendFieldError(body, errors, "time_format", "time_format");
  body += "</div>\n";

  groupOpen("ntp_host");
  body += "<label for=\"ntp_host\">NTP server</label>\n<p class=\"hint\" id=\"ntp_host-hint\">Hostname, optionally hostname:port.</p>\n";
  body += "<input type=\"text\" id=\"ntp_host\" name=\"ntp_host\" value=\"";
  body += htmlEscape(form.ntpHost);
  body += "\"";
  body += ariaAttrs("ntp_host", true);
  body += ">\n";
  appendFieldError(body, errors, "ntp_host", "ntp_host");
  body += "</div>\n";
  body += "</fieldset>\n";

  body += "<fieldset>\n<legend>Web server</legend>\n";
  body += "<p><strong>Web server state:</strong> ";
  body += commandMode.webServerEnabled ? "Enabled" : "Disabled";
  body += " (configured from the serial configuration menu or AT+WEBSERVER).</p>\n";
  body += "<p><strong>Authentication:</strong> ";
  body += (commandMode.webPasswordHash.length() > 0) ? "Password set" : "No password (open)";
  body += "</p>\n";
  body += "<p><a href=\"/config/password\">Change web password</a></p>\n";
  if(commandMode.webPasswordHash.length() > 0)
    body += "<p><a href=\"/config/password/clear\">Clear web password</a></p>\n";
  groupOpen("web_port");
  body += "<label for=\"web_port\">Web server port</label>\n<p class=\"hint\" id=\"web_port-hint\">1 to 65535. Must not conflict with a BBS listener port. Changing the port rebinds the web server after this page is saved.</p>\n";
  body += "<input type=\"number\" id=\"web_port\" name=\"web_port\" min=\"1\" max=\"65535\" step=\"1\" value=\"";
  body += htmlEscape(form.webPort);
  body += "\"";
  body += ariaAttrs("web_port", true);
  body += ">\n";
  appendFieldError(body, errors, "web_port", "web_port");
  body += "</div>\n";
  body += "</fieldset>\n";

  body += "<div class=\"actions\"><button type=\"submit\" class=\"button\">Save settings</button> <a class=\"button button-secondary\" href=\"/\">Cancel</a></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handleConfigGet(ZWebClient &wc, ZWebSession *session)
{
  ZWebConfigForm form;
  fillConfigFormFromCurrent(form);
  ZWebFormErrors noErrors;
  renderConfigPage(wc, session, form, noErrors, 200);
}

void ZWebServer::handleConfigPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  ZWebConfigForm form;
  fillConfigFormFromRequest(req, form);
  ZWebFormErrors errors;
  if(!validateConfigForm(form, errors))
  {
    zwebZeroString(form.wifiPassword);
    renderConfigPage(wc, session, form, errors, 400);
    return;
  }
  bool networkChanged = false;
  bool webPortChanged = false;
  bool preserveChanged = false;
  if(!applyConfigForm(form, networkChanged, webPortChanged, preserveChanged))
  {
    zwebZeroString(form.wifiPassword);
    errors.add("", "Configuration could not be saved.");
    renderConfigPage(wc, session, form, errors, 500);
    return;
  }
  zwebZeroString(form.wifiPassword);
  if(webPortChanged)
  {
    String flash;
    bool flashError = false;
    consumeFlash(session, flash, flashError);
    String body;
    if(networkChanged)
    {
      appendPageStart(body, "Configuration saved", session, false);
      body += "<h1>Configuration saved</h1>\n";
      appendFlash(body, flash, flashError);
      body += "<div class=\"notice notice-success\" role=\"status\"><p><strong>Success:</strong> Configuration saved.</p></div>\n";
      body += "<p>The modem is reconnecting with the new network settings and web server port <strong>";
      body += String(commandMode.webServerPort);
      body += "</strong>.</p>\n";
      body += "<p>Reconnect using the new network settings and web address once the modem is back online. Navigation links are omitted because the current address may no longer be valid.</p>\n";
      appendPageEnd(body);
      sendHttpResponse(wc, 200, body, "text/html; charset=utf-8");
      pendingWifiRestart = true;
      pendingWifiRestartAt = millis() + 250UL;
      if(pendingWifiRestartAt == 0)
        pendingWifiRestartAt = 1;
    }
    else
    {
      String hostPart = zwebExtractHost(wc.hostHeader);
      if(hostPart.length() == 0)
        hostPart = WiFi.localIP().toString();
      String origin = "http://";
      origin += hostPart;
      origin += ":";
      origin += String(commandMode.webServerPort);
      String configUrl = origin;
      configUrl += "/config";
      String statusHref = origin;
      statusHref += "/";
      appendPageStart(body, "Web server port changed", session, true, origin.c_str());
      const char *crumbs[] = { "Status", "Configuration", "Port changed" };
      const char *hrefs[] = { statusHref.c_str(), configUrl.c_str(), nullptr };
      appendBreadcrumbs(body, crumbs, hrefs, 3);
      body += "<h1>Web server port changed</h1>\n";
      appendFlash(body, flash, flashError);
      body += "<div class=\"notice notice-success\" role=\"status\"><p><strong>Success:</strong> Configuration saved.</p></div>\n";
      body += "<p>The web server will listen on port <strong>";
      body += String(commandMode.webServerPort);
      body += "</strong> after this response is sent.</p>\n";
      body += "<p>Continue at <a href=\"";
      body += htmlEscape(configUrl);
      body += "\">";
      body += htmlEscape(configUrl);
      body += "</a>.</p>\n";
      body += "<p><a class=\"button\" href=\"";
      body += htmlEscape(configUrl);
      body += "\">Open configuration</a></p>\n";
      appendPageEnd(body);
      sendHttpResponse(wc, 200, body, "text/html; charset=utf-8");
    }
    pendingApply = true;
    pendingApplyAt = millis() + 250UL;
    if(pendingApplyAt == 0)
      pendingApplyAt = 1;
    return;
  }
  if(session != null)
  {
    session->flash = networkChanged ? "Configuration saved. Reconnecting to Wi-Fi..." : "Configuration saved.";
    session->flashError = false;
  }
  sendRedirect(wc, "/config");
  if(networkChanged)
  {
    pendingWifiRestart = true;
    pendingWifiRestartAt = millis() + 250UL;
    if(pendingWifiRestartAt == 0)
      pendingWifiRestartAt = 1;
  }
}

void ZWebServer::renderPasswordPage(ZWebClient &wc, ZWebSession *session, const ZWebFormErrors &errors, int status)
{
  bool hasPassword = commandMode.webPasswordHash.length() > 0;
  String body;
  appendPageStart(body, "Change web password", session, true);
  const char *crumbs[] = { "Status", "Configuration", "Change password" };
  const char *hrefs[] = { "/", "/config", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 3);
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  appendFlash(body, flash, flashError);
  body += "<h1>Change web password</h1>\n";
  if(!hasPassword)
    body += "<div class=\"notice\" role=\"status\"><p>No web password is currently set. The web interface is open to the local network.</p></div>\n";
  appendErrorSummary(body, errors);
  body += "<form method=\"post\" action=\"/config/password\" id=\"password-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n";
  if(hasPassword)
  {
    body += "<div class=\"form-group";
    if(hasFieldError(errors, "current_password"))
      body += " form-group-error";
    body += "\">\n<label for=\"current_password\">Current password</label>\n<p class=\"hint\" id=\"current_password-hint\">Enter your current web password.</p>\n";
    body += "<input type=\"password\" id=\"current_password\" name=\"current_password\" autocomplete=\"current-password\"";
    if(hasFieldError(errors, "current_password"))
      body += " aria-invalid=\"true\" aria-describedby=\"current_password-hint current_password-error\"";
    else
      body += " aria-describedby=\"current_password-hint\"";
    body += ">\n";
    appendFieldError(body, errors, "current_password", "current_password");
    body += "</div>\n";
  }
  body += "<div class=\"form-group";
  if(hasFieldError(errors, "new_password"))
    body += " form-group-error";
  body += "\">\n<label for=\"new_password\">New password</label>\n<p class=\"hint\" id=\"new_password-hint\">1 to 64 printable ASCII characters. A blank password is not allowed here.</p>\n";
  body += "<input type=\"password\" id=\"new_password\" name=\"new_password\" autocomplete=\"new-password\"";
  if(hasFieldError(errors, "new_password"))
    body += " aria-invalid=\"true\" aria-describedby=\"new_password-hint new_password-error\"";
  else
    body += " aria-describedby=\"new_password-hint\"";
  body += ">\n";
  appendFieldError(body, errors, "new_password", "new_password");
  body += "</div>\n";
  body += "<div class=\"form-group";
  if(hasFieldError(errors, "confirm_password"))
    body += " form-group-error";
  body += "\">\n<label for=\"confirm_password\">Confirm new password</label>\n";
  body += "<input type=\"password\" id=\"confirm_password\" name=\"confirm_password\" autocomplete=\"new-password\"";
  if(hasFieldError(errors, "confirm_password"))
    body += " aria-invalid=\"true\" aria-describedby=\"confirm_password-error\"";
  body += ">\n";
  appendFieldError(body, errors, "confirm_password", "confirm_password");
  body += "</div>\n";
  body += "<div class=\"actions\"><button type=\"submit\" class=\"button\">Change password</button> <a class=\"button button-secondary\" href=\"/config\">Cancel</a></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handlePasswordGet(ZWebClient &wc, ZWebSession *session)
{
  ZWebFormErrors noErrors;
  renderPasswordPage(wc, session, noErrors, 200);
}

void ZWebServer::handlePasswordPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  ZWebFormErrors errors;
  bool hasPassword = commandMode.webPasswordHash.length() > 0;
  String current = getFormString(req, "current_password");
  String newPass = getFormString(req, "new_password");
  String confirm = getFormString(req, "confirm_password");
  bool ok = true;
  if(hasPassword)
  {
    if(current.length() == 0)
    {
      errors.add("current_password", "Enter your current password.");
      ok = false;
    }
    else
    if(!verifyPassword(current, commandMode.webPasswordSalt, commandMode.webPasswordHash))
    {
      errors.add("current_password", "Current password is incorrect.");
      ok = false;
    }
  }
  bool passValid = true;
  if(newPass.length() == 0)
  {
    errors.add("new_password", "Enter a new password.");
    passValid = false;
  }
  else
  if(newPass.length() > 64)
  {
    errors.add("new_password", "The password must be 64 characters or fewer.");
    passValid = false;
  }
  else
  {
    for(unsigned int i=0; i<newPass.length(); i++)
    {
      if((newPass[i] < 0x20) || (newPass[i] > 0x7E))
      {
        errors.add("new_password", "The password must use printable ASCII characters.");
        passValid = false;
        break;
      }
    }
  }
  if(confirm.length() == 0)
  {
    errors.add("confirm_password", "Confirm the new password.");
    ok = false;
  }
  else
  if(passValid && (newPass != confirm))
  {
    errors.add("confirm_password", "The passwords do not match.");
    ok = false;
  }
  zwebZeroString(current);
  if(!ok)
  {
    zwebZeroString(newPass);
    zwebZeroString(confirm);
    renderPasswordPage(wc, session, errors, 400);
    return;
  }
  String newSalt = "";
  String newHash = "";
  if(!hashPassword(newPass, newSalt, newHash))
  {
    zwebZeroString(newPass);
    zwebZeroString(confirm);
    errors.add("", "Could not process the new password.");
    renderPasswordPage(wc, session, errors, 500);
    return;
  }
  zwebZeroString(newPass);
  zwebZeroString(confirm);
  String oldSalt = commandMode.webPasswordSalt;
  String oldHash = commandMode.webPasswordHash;
  commandMode.webPasswordSalt = newSalt;
  commandMode.webPasswordHash = newHash;
  zwebZeroString(newSalt);
  zwebZeroString(newHash);
  if(!commandMode.reSaveConfig(3))
  {
    commandMode.webPasswordSalt = oldSalt;
    commandMode.webPasswordHash = oldHash;
    commandMode.reSaveConfig(1);
    zwebZeroString(oldSalt);
    zwebZeroString(oldHash);
    errors.add("", "The new password could not be saved.");
    renderPasswordPage(wc, session, errors, 500);
    return;
  }
  zwebZeroString(oldSalt);
  zwebZeroString(oldHash);
  invalidateSessions();
  lastAuthSalt = commandMode.webPasswordSalt;
  lastAuthHash = commandMode.webPasswordHash;
  lastAuthInit = true;
  ZWebSession *ns = createSession(false, millis());
  if(ns != null)
  {
    ns->flash = "Password changed. Sign in again.";
    ns->flashError = false;
    setSessionCookie(wc, ns->token);
  }
  sendRedirect(wc, "/login");
}

void ZWebServer::renderPasswordClearPage(ZWebClient &wc, ZWebSession *session, const ZWebFormErrors &errors, int status)
{
  String body;
  appendPageStart(body, "Clear web password", session, true);
  const char *crumbs[] = { "Status", "Configuration", "Clear password" };
  const char *hrefs[] = { "/", "/config", nullptr };
  appendBreadcrumbs(body, crumbs, hrefs, 3);
  String flash;
  bool flashError = false;
  consumeFlash(session, flash, flashError);
  appendFlash(body, flash, flashError);
  body += "<h1>Clear web password</h1>\n";
  appendErrorSummary(body, errors);
  body += "<div class=\"warning-text\"><strong>Warning</strong>Clearing the web password removes protection. Anyone on the local network will be able to change settings without signing in.</div>\n";
  body += "<form method=\"post\" action=\"/config/password/clear\" id=\"password-form\">\n<input type=\"hidden\" name=\"_csrf\" value=\"";
  body += htmlEscape((session != null) ? session->csrf : String(""));
  body += "\">\n<input type=\"hidden\" name=\"confirm\" value=\"1\">\n<div class=\"actions\"><button type=\"submit\" class=\"button button-danger\">Clear password</button> <a class=\"button button-secondary\" href=\"/config\">Cancel</a></div>\n</form>\n";
  appendPageEnd(body);
  sendHttpResponse(wc, status, body, "text/html; charset=utf-8");
}

void ZWebServer::handlePasswordClearGet(ZWebClient &wc, ZWebSession *session)
{
  if(commandMode.webPasswordHash.length() == 0)
  {
    if(session != null)
    {
      session->flash = "No web password is set.";
      session->flashError = false;
    }
    sendRedirect(wc, "/config");
    return;
  }
  ZWebFormErrors noErrors;
  renderPasswordClearPage(wc, session, noErrors, 200);
}

void ZWebServer::handlePasswordClearPost(ZWebClient &wc, ZWebSession *session, const ZWebForm &req)
{
  ZWebFormErrors errors;
  String confirm = getFormString(req, "confirm");
  if(confirm != "1")
  {
    errors.add("", "Confirm that you want to clear the web password.");
    renderPasswordClearPage(wc, session, errors, 400);
    return;
  }
  if(commandMode.webPasswordHash.length() == 0)
  {
    if(session != null)
    {
      session->flash = "No web password is set.";
      session->flashError = false;
    }
    sendRedirect(wc, "/config");
    return;
  }
  String oldSalt = commandMode.webPasswordSalt;
  String oldHash = commandMode.webPasswordHash;
  commandMode.webPasswordSalt = "";
  commandMode.webPasswordHash = "";
  if(!commandMode.reSaveConfig(3))
  {
    commandMode.webPasswordSalt = oldSalt;
    commandMode.webPasswordHash = oldHash;
    commandMode.reSaveConfig(1);
    zwebZeroString(oldSalt);
    zwebZeroString(oldHash);
    errors.add("", "The web password could not be cleared.");
    renderPasswordClearPage(wc, session, errors, 500);
    return;
  }
  zwebZeroString(oldSalt);
  zwebZeroString(oldHash);
  invalidateSessions();
  lastAuthSalt = commandMode.webPasswordSalt;
  lastAuthHash = commandMode.webPasswordHash;
  lastAuthInit = true;
  ZWebSession *ns = createSession(true, millis());
  if(ns != null)
  {
    ns->flash = "Password cleared. The web interface is now open.";
    ns->flashError = false;
    setSessionCookie(wc, ns->token);
  }
  sendRedirect(wc, "/");
}

bool ZWebServer::findHeaderEnd(const String &buf, int &pos)
{
  int idx = buf.indexOf("\r\n\r\n");
  if(idx < 0)
    return false;
  pos = idx;
  return true;
}

bool ZWebServer::parseRequestHeaders(ZWebClient &wc, const String &headerBlock, int &errorStatus)
{
  errorStatus = 0;
  wc.method = "";
  wc.path = "";
  wc.query = "";
  wc.cookieHeader = "";
  wc.contentType = "";
  wc.hostHeader = "";
  wc.contentLength = 0;
  bool firstLine = true;
  bool sawContentLength = false;
  int headerCount = 0;
  int lineStart = 0;
  while(lineStart < (int)headerBlock.length())
  {
    int lineEnd = headerBlock.indexOf("\r\n", lineStart);
    String line;
    if(lineEnd < 0)
    {
      line = headerBlock.substring(lineStart);
      lineStart = headerBlock.length();
    }
    else
    {
      line = headerBlock.substring(lineStart, lineEnd);
      lineStart = lineEnd + 2;
    }
    if((line.indexOf('\r') >= 0) || (line.indexOf('\n') >= 0))
    {
      errorStatus = 400;
      return false;
    }
    if(firstLine)
    {
      firstLine = false;
      int sp1 = line.indexOf(' ');
      if(sp1 <= 0)
      {
        errorStatus = 400;
        return false;
      }
      int sp2 = line.indexOf(' ', sp1 + 1);
      if(sp2 <= sp1 + 1)
      {
        errorStatus = 400;
        return false;
      }
      if(line.indexOf(' ', sp2 + 1) >= 0)
      {
        errorStatus = 400;
        return false;
      }
      String method = line.substring(0, sp1);
      String target = line.substring(sp1 + 1, sp2);
      String version = line.substring(sp2 + 1);
      if((version != "HTTP/1.1") && (version != "HTTP/1.0"))
      {
        errorStatus = 400;
        return false;
      }
      if((method.length() < 1) || (method.length() > 12))
      {
        errorStatus = 400;
        return false;
      }
      for(unsigned int i=0; i<method.length(); i++)
      {
        if((method[i] < 'A') || (method[i] > 'Z'))
        {
          errorStatus = 400;
          return false;
        }
      }
      if((target.length() == 0) || (target[0] != '/'))
      {
        errorStatus = 400;
        return false;
      }
      for(unsigned int i=0; i<target.length(); i++)
      {
        if(((uint8_t)target[i] < 0x20) || (target[i] == 0x7F))
        {
          errorStatus = 400;
          return false;
        }
      }
      int q = target.indexOf('?');
      if(q >= 0)
      {
        wc.path = target.substring(0, q);
        wc.query = target.substring(q + 1);
      }
      else
      {
        wc.path = target;
        wc.query = "";
      }
      wc.method = method;
      continue;
    }
    if(line.length() == 0)
      continue;
    headerCount++;
    if(headerCount > ZWEB_MAX_HEADERS)
    {
      errorStatus = 413;
      return false;
    }
    int colon = line.indexOf(':');
    if(colon <= 0)
    {
      errorStatus = 400;
      return false;
    }
    String name = line.substring(0, colon);
    name.trim();
    name.toLowerCase();
    if(name.length() == 0)
    {
      errorStatus = 400;
      return false;
    }
    for(unsigned int i=0; i<name.length(); i++)
    {
      char ch = name[i];
      if(!(((ch >= 'a') && (ch <= 'z')) || ((ch >= '0') && (ch <= '9')) || (ch == '-')))
      {
        errorStatus = 400;
        return false;
      }
    }
    String value = line.substring(colon + 1);
    value.trim();
    if(name == "transfer-encoding")
    {
      errorStatus = 400;
      return false;
    }
    else
    if(name == "content-length")
    {
      if(sawContentLength)
      {
        errorStatus = 400;
        return false;
      }
      sawContentLength = true;
      if(value.length() == 0)
      {
        errorStatus = 400;
        return false;
      }
      unsigned long val = 0;
      bool tooBig = false;
      for(unsigned int i=0; i<value.length(); i++)
      {
        char ch = value[i];
        if((ch < '0') || (ch > '9'))
        {
          errorStatus = 400;
          return false;
        }
        if(val > 1000000UL)
        {
          tooBig = true;
          break;
        }
        val = (val * 10UL) + (unsigned long)(ch - '0');
      }
      if(tooBig || (val > ZWEB_MAX_BODY_BYTES))
      {
        errorStatus = 413;
        return false;
      }
      wc.contentLength = (size_t)val;
    }
    else
    if(name == "content-type")
      wc.contentType = value;
    else
    if(name == "host")
      wc.hostHeader = value;
    else
    if(name == "cookie")
    {
      if(wc.cookieHeader.length() > 0)
        wc.cookieHeader += "; ";
      wc.cookieHeader += value;
    }
  }
  if(firstLine)
  {
    errorStatus = 400;
    return false;
  }
  if(wc.method == "POST")
  {
    if(!sawContentLength)
    {
      errorStatus = 400;
      return false;
    }
    String ct = wc.contentType;
    int semi = ct.indexOf(';');
    if(semi >= 0)
      ct = ct.substring(0, semi);
    ct.trim();
    ct.toLowerCase();
    if(ct != "application/x-www-form-urlencoded")
    {
      errorStatus = 415;
      return false;
    }
  }
  return true;
}

void ZWebServer::processRequest(ZWebClient &wc, ZWebSession *session)
{
  unsigned long now = millis();
  if((wc.method == "GET") && (wc.path == "/style.css"))
  {
    handleStyleCss(wc);
    return;
  }
  if((wc.method == "GET") && (wc.path == "/favicon.ico"))
  {
    handleFavicon(wc);
    return;
  }
  if(wc.query.length() > 0)
  {
    ZWebForm queryForm;
    if(!parseFormUrlEncoded(wc.query, queryForm))
    {
      sendErrorPage(wc, null, 400, "Bad request", "The request query string is malformed.");
      return;
    }
  }
  bool hasPassword = commandMode.webPasswordHash.length() > 0;
  if(wc.path == "/login")
  {
    if(wc.method == "GET")
    {
      handleLoginGet(wc, session, now);
      return;
    }
    if(wc.method == "POST")
    {
      if(session == null)
      {
        sendErrorPage(wc, null, 403, "Session required", "Your session is missing or has expired. Reload the login page and try again.");
        return;
      }
      ZWebForm form;
      if(!parseFormUrlEncoded(wc.body, form))
      {
        sendErrorPage(wc, session, 400, "Bad request", "The form data is malformed.");
        return;
      }
      if(!validateCsrf(form, session))
      {
        sendErrorPage(wc, session, 403, "Forbidden", "The form security token was missing or invalid. Reload the login page and try again.");
        return;
      }
      handleLoginPost(wc, session, form, now);
      return;
    }
    sendErrorPage(wc, session, 405, "Method not allowed", "That method is not allowed for this page.");
    return;
  }
  if(wc.path == "/logout")
  {
    if(wc.method == "POST")
    {
      if(session == null)
      {
        sendErrorPage(wc, null, 403, "Session required", "Your session is missing or has expired.");
        return;
      }
      ZWebForm form;
      if(!parseFormUrlEncoded(wc.body, form))
      {
        sendErrorPage(wc, session, 400, "Bad request", "The form data is malformed.");
        return;
      }
      if(!validateCsrf(form, session))
      {
        sendErrorPage(wc, session, 403, "Forbidden", "The form security token was missing or invalid.");
        return;
      }
      handleLogoutPost(wc, session, form, now);
      return;
    }
    sendErrorPage(wc, session, 405, "Method not allowed", "That method is not allowed for this page.");
    return;
  }
  if((wc.method != "GET") && (wc.method != "POST"))
  {
    sendErrorPage(wc, session, 405, "Method not allowed", "That method is not supported.");
    return;
  }
  bool isPost = (wc.method == "POST");
  if(hasPassword)
  {
    if((session == null) || (!session->authenticated))
    {
      if(!isPost)
      {
        sendRedirect(wc, "/login");
        return;
      }
      if(session == null)
      {
        sendErrorPage(wc, null, 403, "Session required", "Your session is missing or has expired. Reload the page and try again.");
        return;
      }
      sendErrorPage(wc, session, 401, "Sign in required", "You must sign in before making changes.");
      return;
    }
  }
  else
  {
    if(!isPost)
    {
      if(session == null)
      {
        session = createSession(true, now);
        if(session != null)
          setSessionCookie(wc, session->token);
      }
      else
      {
        session->authenticated = true;
        session->lastSeen = now;
      }
      if(session == null)
      {
        sendErrorPage(wc, null, 500, "Internal error", "Could not create a session.");
        return;
      }
    }
    else
    {
      if(session == null)
      {
        sendErrorPage(wc, null, 403, "Session required", "Your session is missing or has expired. Reload the page and try again.");
        return;
      }
    }
  }
  ZWebForm form;
  if(isPost)
  {
    if(!parseFormUrlEncoded(wc.body, form))
    {
      sendErrorPage(wc, session, 400, "Bad request", "The form data is malformed.");
      return;
    }
    if(!validateCsrf(form, session))
    {
      sendErrorPage(wc, session, 403, "Forbidden", "The form security token was missing or invalid. Reload the page and try again.");
      return;
    }
  }
  bool mutationPost = isPost &&
      ((wc.path == "/phonebook/new") ||
       (wc.path == "/phonebook/edit") ||
       (wc.path == "/phonebook/delete") ||
       (wc.path == "/config") ||
       (wc.path == "/config/password") ||
       (wc.path == "/config/password/clear"));
  if(mutationPost && (currMode != &commandMode))
  {
    sendErrorPage(wc, session, 409, "Conflict", "Settings cannot be changed while the modem is not in command mode. Exit the serial configuration wizard, stream, or print mode and try again.");
    return;
  }
  if(!isPost)
  {
    if(wc.path == "/")
    {
      handleStatusGet(wc, session);
      return;
    }
    if(wc.path == "/phonebook")
    {
      handlePhonebookListGet(wc, session);
      return;
    }
    if(wc.path == "/phonebook/new")
    {
      handlePhonebookNewGet(wc, session);
      return;
    }
    if(wc.path.startsWith("/phonebook/edit/"))
    {
      handlePhonebookEditGet(wc, session, wc.path.substring(16));
      return;
    }
    if(wc.path.startsWith("/phonebook/delete/"))
    {
      handlePhonebookDeleteGet(wc, session, wc.path.substring(18));
      return;
    }
    if(wc.path == "/config")
    {
      handleConfigGet(wc, session);
      return;
    }
    if(wc.path == "/config/password")
    {
      handlePasswordGet(wc, session);
      return;
    }
    if(wc.path == "/config/password/clear")
    {
      handlePasswordClearGet(wc, session);
      return;
    }
    sendErrorPage(wc, session, 404, "Not found", "The requested page was not found.");
    return;
  }
  else
  {
    if(wc.path == "/phonebook/new")
    {
      handlePhonebookNewPost(wc, session, form);
      return;
    }
    if(wc.path == "/phonebook/edit")
    {
      handlePhonebookEditPost(wc, session, form);
      return;
    }
    if(wc.path == "/phonebook/delete")
    {
      handlePhonebookDeletePost(wc, session, form);
      return;
    }
    if(wc.path == "/config")
    {
      handleConfigPost(wc, session, form);
      return;
    }
    if(wc.path == "/config/password")
    {
      handlePasswordPost(wc, session, form);
      return;
    }
    if(wc.path == "/config/password/clear")
    {
      handlePasswordClearPost(wc, session, form);
      return;
    }
    if((wc.path == "/") || (wc.path == "/phonebook") ||
       (wc.path == "/style.css") || (wc.path == "/favicon.ico") ||
       wc.path.startsWith("/phonebook/edit/") ||
       wc.path.startsWith("/phonebook/delete/"))
    {
      sendErrorPage(wc, session, 405, "Method not allowed", "That method is not allowed for this page.");
      return;
    }
    sendErrorPage(wc, session, 404, "Not found", "The requested page was not found.");
    return;
  }
}

void ZWebServer::resetClient(ZWebClient &wc)
{
  wc.active = false;
  wc.headersParsed = false;
  wc.waitingBody = false;
  wc.startMs = 0;
  wc.rawHeaders = "";
  wc.body = "";
  wc.contentLength = 0;
  wc.method = "";
  wc.path = "";
  wc.query = "";
  wc.cookieHeader = "";
  wc.contentType = "";
  wc.hostHeader = "";
  wc.extraHeaders = "";
}

void ZWebServer::closeClient(ZWebClient &wc)
{
  wc.client.stop();
  resetClient(wc);
}

void ZWebServer::serviceClient(ZWebClient &wc, unsigned long now)
{
  if(!wc.active)
    return;
  if((unsigned long)(now - wc.startMs) > ZWEB_REQUEST_TIMEOUT_MS)
  {
    closeClient(wc);
    return;
  }
  if(!wc.headersParsed)
  {
    int avail = wc.client.available();
    if(avail > 0)
    {
      uint8_t buf[256];
      int toRead = (avail > (int)sizeof(buf)) ? (int)sizeof(buf) : avail;
      int n = wc.client.read(buf, toRead);
      for(int i=0; i<n; i++)
        wc.rawHeaders += (char)buf[i];
      int pos = -1;
      if(findHeaderEnd(wc.rawHeaders, pos))
      {
        if((pos + 4) > ZWEB_MAX_HEADER_BYTES)
        {
          sendErrorPage(wc, null, 413, "Request too large", "The request headers are too large.");
          return;
        }
        String headerBlock = wc.rawHeaders.substring(0, pos);
        String initialBody = wc.rawHeaders.substring(pos + 4);
        wc.rawHeaders = "";
        int errStatus = 0;
        if(!parseRequestHeaders(wc, headerBlock, errStatus))
        {
          String msg = "The request is malformed.";
          if(errStatus == 413)
            msg = "The request body is too large.";
          else
          if(errStatus == 415)
            msg = "POST requests must use application/x-www-form-urlencoded.";
          sendErrorPage(wc, null, errStatus, (errStatus == 413) ? "Request too large" : "Bad request", msg);
          return;
        }
        wc.headersParsed = true;
        if(wc.method == "POST")
        {
          if(wc.contentLength > ZWEB_MAX_BODY_BYTES)
          {
            sendErrorPage(wc, null, 413, "Request too large", "The request body is too large.");
            return;
          }
          if(initialBody.length() > wc.contentLength)
            initialBody = initialBody.substring(0, wc.contentLength);
          wc.body = initialBody;
          if(wc.body.length() >= wc.contentLength)
          {
            wc.waitingBody = false;
            ZWebSession *sess = sessionFromCookie(wc.cookieHeader, millis());
            processRequest(wc, sess);
            return;
          }
          wc.waitingBody = true;
        }
        else
        {
          wc.body = "";
          ZWebSession *sess = sessionFromCookie(wc.cookieHeader, millis());
          processRequest(wc, sess);
          return;
        }
        return;
      }
      if(wc.rawHeaders.length() > ZWEB_MAX_HEADER_BYTES)
      {
        sendErrorPage(wc, null, 413, "Request too large", "The request headers are too large.");
        return;
      }
      return;
    }
    if(!wc.client.connected())
      closeClient(wc);
    return;
  }
  if(wc.waitingBody)
  {
    int avail = wc.client.available();
    if(avail > 0)
    {
      int remaining = (int)wc.contentLength - (int)wc.body.length();
      if(remaining <= 0)
      {
        wc.waitingBody = false;
        ZWebSession *sess = sessionFromCookie(wc.cookieHeader, millis());
        processRequest(wc, sess);
        return;
      }
      uint8_t buf[256];
      int toRead = avail;
      if(toRead > remaining)
        toRead = remaining;
      if(toRead > (int)sizeof(buf))
        toRead = (int)sizeof(buf);
      int n = wc.client.read(buf, toRead);
      for(int i=0; i<n; i++)
        wc.body += (char)buf[i];
      if(wc.body.length() >= wc.contentLength)
      {
        wc.waitingBody = false;
        ZWebSession *sess = sessionFromCookie(wc.cookieHeader, millis());
        processRequest(wc, sess);
        return;
      }
    }
    else
    if(!wc.client.connected())
      closeClient(wc);
  }
}

void ZWebServer::acceptClients(unsigned long now)
{
  if(server == null)
    return;
  int activeCount = 0;
  for(int i=0; i<ZWEB_MAX_CLIENTS; i++)
  {
    if(clients[i].active)
      activeCount++;
  }
  while((activeCount < ZWEB_MAX_CLIENTS) && server->hasClient())
  {
    WiFiClient nc = server->available();
    if(!nc.connected())
    {
      nc.stop();
      break;
    }
    int slot = -1;
    for(int i=0; i<ZWEB_MAX_CLIENTS; i++)
    {
      if(!clients[i].active)
      {
        slot = i;
        break;
      }
    }
    if(slot < 0)
    {
      nc.stop();
      break;
    }
    resetClient(clients[slot]);
    clients[slot].client = nc;
    clients[slot].active = true;
    clients[slot].startMs = now;
    activeCount++;
  }
}

void ZWebServer::stopServer()
{
  for(int i=0; i<ZWEB_MAX_CLIENTS; i++)
  {
    if(clients[i].active)
      closeClient(clients[i]);
  }
  if(server != null)
  {
    server->stop();
    server->close();
    delete server;
    server = null;
  }
  serverPort = 0;
}

void ZWebServer::startServer(int port)
{
  if(server != null)
    stopServer();
  server = new WiFiServer((uint16_t)port);
  if(server == null)
    return;
  server->begin();
  serverPort = port;
  nextStartAttemptMs = 0;
}

void ZWebServer::ensureListener(unsigned long now)
{
  if(pendingApply)
    return;
  if(!commandMode.webServerEnabled)
  {
    if(server != null)
      stopServer();
    nextStartAttemptMs = 0;
    return;
  }
  if(WiFi.status() != WL_CONNECTED)
  {
    if(server != null)
      stopServer();
    if((nextStartAttemptMs == 0) || ((long)(now - nextStartAttemptMs) >= 0))
      nextStartAttemptMs = now + 5000UL;
    return;
  }
  int port = commandMode.webServerPort;
  if((port < 1) || (port > 65535))
    return;
  if(server != null)
  {
    if(serverPort == port)
      return;
    stopServer();
  }
  if((nextStartAttemptMs != 0) && ((long)(now - nextStartAttemptMs) < 0))
    return;
  if(WiFiServerNode::FindServer(port) != null)
  {
    nextStartAttemptMs = now + 5000UL;
    return;
  }
  startServer(port);
}

void ZWebServer::applyConfig()
{
  bool en = commandMode.webServerEnabled;
  int port = commandMode.webServerPort;
  if((port < 1) || (port > 65535))
    port = 80;
  lastWifiUp = (WiFi.status() == WL_CONNECTED);
  if((!lastAuthInit) ||
     (lastAuthSalt != commandMode.webPasswordSalt) ||
     (lastAuthHash != commandMode.webPasswordHash))
  {
    lastAuthSalt = commandMode.webPasswordSalt;
    lastAuthHash = commandMode.webPasswordHash;
    lastAuthInit = true;
    invalidateSessions();
  }
  if(!en)
  {
    if(server != null)
      stopServer();
    nextStartAttemptMs = 0;
    return;
  }
  if(WiFi.status() != WL_CONNECTED)
  {
    if(server != null)
      stopServer();
    if((nextStartAttemptMs == 0) || ((long)(millis() - nextStartAttemptMs) >= 0))
      nextStartAttemptMs = millis() + 5000UL;
    return;
  }
  if((server != null) && (serverPort == port))
    return;
  if(server != null)
    stopServer();
  if(WiFiServerNode::FindServer(port) != null)
  {
    nextStartAttemptMs = millis() + 5000UL;
    return;
  }
  startServer(port);
}

void ZWebServer::handleDeferred(unsigned long now)
{
  if(pendingApply && ((long)(now - pendingApplyAt) >= 0))
  {
    pendingApply = false;
    applyConfig();
  }
  if(pendingWifiRestart && ((long)(now - pendingWifiRestartAt) >= 0))
  {
    pendingWifiRestart = false;
    if(wifiSSI.length() > 0)
    {
      connectWifi(wifiSSI.c_str(), wifiPW.c_str(), staticIP, staticDNS, staticGW, staticSN);
      nextReconnectDelay = DEFAULT_RECONNECT_DELAY;
    }
    applyConfig();
  }
}

void ZWebServer::loop()
{
  unsigned long now = millis();
  handleDeferred(now);
  now = millis();
  bool wifiUp = (WiFi.status() == WL_CONNECTED);
  if(wifiUp != lastWifiUp)
  {
    if(server != null)
      stopServer();
    lastWifiUp = wifiUp;
    nextStartAttemptMs = 0;
  }
  pruneSessions(now);
  ensureListener(now);
  if(server != null)
    acceptClients(now);
  for(int i=0; i<ZWEB_MAX_CLIENTS; i++)
  {
    if(clients[i].active)
      serviceClient(clients[i], millis());
  }
}

#else

typedef int zwebserver_disabled_t;

#endif
