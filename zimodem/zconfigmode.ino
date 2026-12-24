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

void ZConfig::switchTo()
{
  debugPrintf("\r\nMode:Config\r\n");
  currMode=&configMode;
  serial.setFlowControlType(commandMode.serial.getFlowControlType());
  serial.setPetsciiMode(commandMode.serial.isPetsciiMode());
  savedEcho=commandMode.doEcho;
  newListen=commandMode.preserveListeners;
  commandMode.doEcho=true;
  serverSpec.port=6502;
  serverSpec.flagsBitmap=commandMode.getConfigFlagBitmap() & (~FLAG_ECHO);
  if(servs)
    serverSpec = *servs;
  serial.setXON(true);
  showMenu=true;
  EOLN=commandMode.EOLN;
  EOLNC=EOLN.c_str();
  currState = ZCFGMENU_MAIN;
  lastNumber=0;
  lastAddress="";
  lastOptions="";
  settingsChanged=false;
  lastNumNetworks=0;
  lastIP=(staticIP != null)?*staticIP:WiFi.localIP();
  lastDNS=(staticDNS != null)?*staticDNS:IPAddress(192,168,0,1);
  lastGW=(staticGW != null)?*staticGW:IPAddress(192,168,0,1);
  lastSN=(staticSN != null)?*staticSN:IPAddress(255,255,255,0);
#if INCLUDE_WEBSERVER
  webEnabledDraft=commandMode.webServerEnabled;
  webPortDraft=commandMode.webServerPort;
  webPasswordChanged=false;
  webPasswordSetDraft=false;
  webSkipNextLF=false;
  clearWebPasswordDraft();
  commandMode.webPassPrompt=false;
  commandMode.webPassSkipLF=false;
#endif
}

void ZConfig::clearWebPasswordDraft()
{
  for(unsigned int i=0; i<webPasswordDraft.length(); i++)
    webPasswordDraft.setCharAt(i,0);
  webPasswordDraft="";
}

bool ZConfig::webPortConflicts(int port, bool includePlanned)
{
  if((port < 1) || (port > 65535))
    return true;
  if(WiFiServerNode::FindServer(port) != null)
    return true;
  if(includePlanned && newListen && (serverSpec.port == port))
    return true;
  return false;
}

bool ZConfig::validateWebDraft()
{
  if((webPortDraft < 1) || (webPortDraft > 65535))
    return false;
  if(!webEnabledDraft)
    return true;
  if(newListen && (serverSpec.port == webPortDraft))
    return false;
  bool willDestroyAll = (!newListen) && commandMode.preserveListeners;
  if((!willDestroyAll) && (WiFiServerNode::FindServer(webPortDraft) != null))
    return false;
  return true;
}

bool ZConfig::applyWebDraft()
{
#if INCLUDE_WEBSERVER
  String newSalt="";
  String newHash="";
  if(webPasswordChanged && webPasswordSetDraft)
  {
    if(!ZWebServer::hashPassword(webPasswordDraft,newSalt,newHash))
    {
      for(unsigned int i=0; i<newSalt.length(); i++) newSalt.setCharAt(i,0);
      for(unsigned int i=0; i<newHash.length(); i++) newHash.setCharAt(i,0);
      return false;
    }
  }
  commandMode.webServerEnabled = webEnabledDraft;
  commandMode.webServerPort = webPortDraft;
  if(webPasswordChanged)
  {
    if(webPasswordSetDraft)
    {
      commandMode.webPasswordSalt = newSalt;
      commandMode.webPasswordHash = newHash;
    }
    else
    {
      commandMode.webPasswordSalt = "";
      commandMode.webPasswordHash = "";
    }
  }
  for(unsigned int i=0; i<newSalt.length(); i++) newSalt.setCharAt(i,0);
  for(unsigned int i=0; i<newHash.length(); i++) newHash.setCharAt(i,0);
  newSalt="";
  newHash="";
  webPasswordChanged=false;
  webPasswordSetDraft=false;
  clearWebPasswordDraft();
#endif
  return true;
}

void ZConfig::serialIncoming()
{
#if INCLUDE_WEBSERVER
  if(webSkipNextLF && (HWSerial.available()>0))
  {
    if(HWSerial.peek() == commandMode.LF[0])
      HWSerial.read();
    webSkipNextLF=false;
  }
  if(currState == ZCFGMENU_WEBPW)
  {
    commandMode.webPassPrompt = true;
    bool crReceived = commandMode.readSerialStream();
    if(!crReceived)
      return;
    int len = commandMode.eon;
    String line = "";
    line.reserve(len);
    for(int i=0; i<len; i++)
    {
      char ch = (char)commandMode.nbuf[i];
      if(commandMode.serial.isPetsciiMode())
        ch = petToAsc(ch);
      line += ch;
    }
    memset(commandMode.nbuf,0,MAX_COMMAND_SIZE);
    commandMode.eon = 0;
    commandMode.webPassPrompt = false;
    commandMode.webPassSkipLF = false;
    webSkipNextLF = true;
    if(len == 0)
    {
      for(unsigned int i=0; i<line.length(); i++) line.setCharAt(i,0);
      line="";
      currState = ZCFGMENU_WEBMENU;
      showMenu = true;
      return;
    }
    bool valid = (len <= 64);
    for(int i=0; valid && (i<len); i++)
    {
      char ch = line[i];
      if((ch < 0x20) || (ch > 0x7E))
        valid = false;
    }
    if(!valid)
    {
      for(unsigned int i=0; i<line.length(); i++) line.setCharAt(i,0);
      line="";
      serial.printf("%sInvalid password. Use 1-64 printable ASCII characters.%s",EOLNC,EOLNC);
      commandMode.webPassPrompt = true;
      commandMode.webPassSkipLF = false;
      showMenu = true;
      return;
    }
    if(line == "-")
    {
      webPasswordChanged = true;
      webPasswordSetDraft = false;
      clearWebPasswordDraft();
      currState = ZCFGMENU_WEBMENU;
      settingsChanged = true;
      showMenu = true;
      for(unsigned int i=0; i<line.length(); i++) line.setCharAt(i,0);
      line="";
      return;
    }
    webPasswordDraft = line;
    webPasswordChanged = true;
    webPasswordSetDraft = true;
    settingsChanged = true;
    currState = ZCFGMENU_WEBMENU;
    showMenu = true;
    for(unsigned int i=0; i<line.length(); i++) line.setCharAt(i,0);
    line="";
    return;
  }
#endif
  bool crReceived=commandMode.readSerialStream();
  if(crReceived)
  {
    doModeCommand();
  }
}

void ZConfig::switchBackToCommandMode()
{
  debugPrintf("\r\nMode:Command\r\n");
#if INCLUDE_WEBSERVER
  clearWebPasswordDraft();
  webPasswordChanged=false;
  webPasswordSetDraft=false;
  webSkipNextLF=false;
  commandMode.webPassPrompt=false;
  commandMode.webPassSkipLF=false;
#endif
  commandMode.doEcho=savedEcho;
  currMode = &commandMode;
}

void ZConfig::doModeCommand()
{
  String cmd = commandMode.getNextSerialCommand();
  char c='?';
  char sc='?';
  for(int i=0;i<cmd.length();i++)
  {
    if(cmd[i]>32)
    {
      c=lc(cmd[i]);
      if((i<cmd.length()-1)
      &&(cmd[i+1]>32))
        sc=lc(cmd[i+1]);
      break;
    }
  }
  switch(currState)
  {
    case ZCFGMENU_MAIN:
    {
      if((c=='q')||(cmd.length()==0))
      {
        if(settingsChanged)
        {
          currState=ZCFGMENU_WICONFIRM;
          showMenu=true;
        }
        else
        {
          commandMode.showInitMessage();
          switchBackToCommandMode();
          return;
        }
      }
      else
      if(c=='a') // add to phonebook
      {
        currState=ZCFGMENU_NUM;
        showMenu=true;
      }
      else
      if(c=='w') // wifi
      {
        currState=ZCFGMENU_WIMENU;
        showMenu=true;
      }
      else
      if(c=='h') // host
      {
        currState=ZCFGMENU_NEWHOST;
        showMenu=true;
      }
      else
      if(c=='f') // flow control
      {
        currState=ZCFGMENU_FLOW;
        showMenu=true;
      }
      else
      if((c=='p')&&(sc=='e')) // petscii translation toggle
      {
        commandMode.serial.setPetsciiMode(!commandMode.serial.isPetsciiMode());
        serial.setPetsciiMode(commandMode.serial.isPetsciiMode());
        settingsChanged=true;
        showMenu=true;
      }
      else
      if((c=='p')&&(sc=='r')) // print spec
      {
        currState=ZCFGMENU_NEWPRINT;
        showMenu=true;
      }
      else
      if(c=='e') // echo
      {
        savedEcho = !savedEcho;
        settingsChanged=true;
        showMenu=true;
      }
      else
      if(c=='b') // bbs
      {
        currState=ZCFGMENU_BBSMENU;
        showMenu=true;
      }
#if INCLUDE_WEBSERVER
      else
      if(c=='s') // web server
      {
        currState=ZCFGMENU_WEBMENU;
        showMenu=true;
      }
#endif
      else
      if(c>47 && c<58) // its a phonebook entry!
      {
        PhoneBookEntry *pb=PhoneBookEntry::findPhonebookEntry(cmd);
        if(pb == null)
        {
          serial.printf("%s%sPhone number not found: '%s'.%s%s",EOLNC,EOLNC,cmd.c_str(),EOLNC,EOLNC);
          currState=ZCFGMENU_MAIN;
          showMenu=true;
        }
        else
        {
          lastNumber = pb->number;
          lastAddress = pb->address;
          lastOptions = pb->modifiers;
          lastNotes = pb->notes;
          currState=ZCFGMENU_ADDRESS;
          showMenu=true;
        }
      }
      else
      {
        showMenu=true; // re-show the menu
      }
      break;
    }
    case ZCFGMENU_WICONFIRM:
    {
      if((cmd.length()==0)||(c=='n'))
      {
        commandMode.showInitMessage();
        switchBackToCommandMode();
        return;
      }
      else
      if(c=='y')
      {
#if INCLUDE_WEBSERVER
        if(!validateWebDraft())
        {
          serial.printf("%sInvalid web server port or port conflicts with a BBS listener. Return to a menu to fix it.%s",EOLNC,EOLNC);
          currState=ZCFGMENU_MAIN;
          showMenu=true;
          break;
        }
        if(!applyWebDraft())
        {
          serial.printf("%sFailed to configure web server password.%s",EOLNC,EOLNC);
          showMenu=true;
          break;
        }
        webServer.suspend();
#endif
        if(newListen != commandMode.preserveListeners)
        {
          commandMode.preserveListeners=newListen;
          if(!newListen)
          {
            SPIFFS.remove("/zlisteners.txt");
            WiFiServerNode::DestroyAllServers();
          }
          else
          {
            commandMode.ringCounter=1;
            commandMode.autoStreamMode=true;
            WiFiServerNode *s=WiFiServerNode::FindServer(serverSpec.port);
            if(s != null)
              delete s;
            s = new WiFiServerNode(serverSpec.port,serverSpec.flagsBitmap);
            WiFiServerNode::SaveWiFiServers();
          }
        }
        else
        if(commandMode.preserveListeners)
        {
          WiFiServerNode *s = WiFiServerNode::FindServer(serverSpec.port);
          if( s != null)
          {
            if(s->flagsBitmap != serverSpec.flagsBitmap)
            {
              s->flagsBitmap = serverSpec.flagsBitmap;
            }
          }
          else
          {
            WiFiServerNode::DestroyAllServers();
            s = new WiFiServerNode(serverSpec.port,serverSpec.flagsBitmap);
            WiFiServerNode::SaveWiFiServers();
            commandMode.updateAutoAnswer();
          }
        }
        if(!commandMode.reSaveConfig(3))
          serial.printf("%sFailed to save Settings.%s",EOLNC,EOLNC);
        else
          serial.printf("%sSettings saved.%s",EOLNC,EOLNC);
#if INCLUDE_WEBSERVER
        webServer.applyConfig();
#endif
        clearWebPasswordDraft();
        commandMode.showInitMessage();
        WiFiServerNode::SaveWiFiServers();
        switchBackToCommandMode();
        return;
      }
      else
        showMenu=true;
      break;
    }
    case ZCFGMENU_NUM:
    {
      PhoneBookEntry *pb=PhoneBookEntry::findPhonebookEntry(cmd);
      if(pb != null)
      {
        serial.printf("%s%sNumber already exists '%s'.%s%s",EOLNC,EOLNC,cmd.c_str(),EOLNC,EOLNC);
        currState=ZCFGMENU_MAIN;
        showMenu=true;
      }
      else
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_MAIN;
        showMenu=true;
      }
      else
      {
        lastNumber = atol((char *)cmd.c_str());
        lastAddress = "";
        int flagsBitmap = commandMode.getConfigFlagBitmap();
        flagsBitmap = flagsBitmap & (~FLAG_ECHO);
        ConnSettings flags(flagsBitmap);
        lastOptions = flags.getFlagString();
        lastNotes = "";
        currState=ZCFGMENU_ADDRESS;
        showMenu=true;
      }
      break;
    }
    case ZCFGMENU_NEWPORT:
    {
      if(cmd.length()>0)
      {
        int newPort = atoi((char *)cmd.c_str());
#if INCLUDE_WEBSERVER
        if(webEnabledDraft && (newPort == webPortDraft) && (newPort > 0))
        {
          serial.printf("%sPort %d is already used by the web server.%s%s",EOLNC,newPort,EOLNC,EOLNC);
          showMenu=true;
          break;
        }
#endif
        serverSpec.port = newPort;
        settingsChanged=true;
      }
      currState=ZCFGMENU_BBSMENU;
      showMenu=true;
      break;
    }
    case ZCFGMENU_ADDRESS:
    {
      PhoneBookEntry *entry = PhoneBookEntry::findPhonebookEntry(lastNumber);
      if(cmd.equalsIgnoreCase("delete") && (entry != null))
      {
        delete entry;
        currState=ZCFGMENU_MAIN;
        serial.printf("%sPhonebook entry deleted.%s%s",EOLNC,EOLNC,EOLNC);
      }
      else
      if((cmd.length()==0) && (entry != null))
          currState=ZCFGMENU_NOTES; // just keep old values
      else
      {
        if(!validateHostInfo((uint8_t *)cmd.c_str()))
          serial.printf("%sInvalid address format (hostname:port) or (user:pass@hostname:port) for '%s'.%s%s",EOLNC,cmd.c_str(),EOLNC,EOLNC);
        else
        {
          lastAddress = cmd;
          currState=ZCFGMENU_NOTES;
          if(lastAddress.indexOf("@")>0)
          {
            int x = lastOptions.indexOf("S"); 
            if(x<0)
              lastOptions += "S";
            else
              lastOptions = lastOptions.substring(0,x) + lastOptions.substring(x+1);
          }
        }
      }
      showMenu=true; // re-show the menu
      break;
    }
    case ZCFGMENU_BBSMENU:
    {
      if(cmd.length()==0)
        currState=ZCFGMENU_MAIN;
      else
      {
        ConnSettings flags(serverSpec.flagsBitmap);
        bool changed=false;
        switch(c)
        {
        case 'h':
          currState=ZCFGMENU_NEWPORT;
          break;
        case 'd':
          if(newListen)
          {
            newListen=false;
            changed=true;
          }
          break;
        case 'p': 
          if(newListen)
          {
            flags.petscii=!flags.petscii;
            changed=true;
          }
          break;
        case 't': 
          if(newListen)
          {
            flags.telnet=!flags.telnet;
            changed=true;
          }
          break;
        case 'e':
          if(newListen)
          {
            flags.echo=!flags.echo;
            changed=true;
          }
          else
          {
#if INCLUDE_WEBSERVER
            if(webEnabledDraft && (serverSpec.port == webPortDraft))
            {
              serial.printf("%sPort %d is already used by the web server.%s%s",EOLNC,serverSpec.port,EOLNC,EOLNC);
              break;
            }
#endif
            newListen=true;
            changed=true;
          }
          break;
        case 'f':
          if(newListen)
          {
            if(flags.xonxoff)
            {
              flags.xonxoff=false;
              flags.rtscts=true; 
            }
            else
            if(flags.rtscts)
              flags.rtscts=false;
            else
              flags.xonxoff=true;
            changed=true;
          }
          break;
        case 's': 
          if(newListen)
          {
            flags.secure=!flags.secure;
            changed=true;
          }
          break;
         
        default:
          serial.printf("%sInvalid option '%s'.%s%s",EOLNC,cmd.c_str(),EOLNC,EOLNC);
          break;
        }
        if(changed)
        {
          settingsChanged=true;
          serverSpec.flagsBitmap = flags.getBitmap();
        }
      }
      showMenu=true;
      break;
    }
    case ZCFGMENU_SUBNET:
    {
      if(cmd.length()==0)
        currState=ZCFGMENU_NETMENU;
      else
      {
        IPAddress *newaddr = ConnSettings::parseIP(cmd.c_str());
        if(newaddr==null)
          serial.printf("%sBad address (%s).%s",EOLNC,cmd.c_str(),EOLNC);
        else
        {
          currState=ZCFGMENU_NETMENU;
          switch(netOpt)
          {
          case 'i': lastIP = *newaddr; break;
          case 'd': lastDNS = *newaddr; break;
          case 'g': lastGW = *newaddr; break;
          case 's': lastSN = *newaddr; break;
          }
          delete newaddr;
        }
      }
      showMenu=true;
      break;
    }
    case ZCFGMENU_NETMENU:
    {
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_MAIN;
        if((staticIP==null)&&(useDHCP))
        {}
        else
        if(useDHCP)
        {
          setNewStaticIPs(null,null,null,null);
          if(!connectWifi(wifiSSI.c_str(),wifiPW.c_str(),staticIP,staticDNS,staticGW,staticSN))
            serial.printf("%sUnable to connect to %s. :(%s",EOLNC,wifiSSI.c_str(),EOLNC);
          settingsChanged=true;
        }
        else
        if((staticIP==null)
        ||(*staticIP != lastIP)
        ||(*staticDNS != lastDNS)
        ||(*staticGW != lastGW)
        ||(*staticSN != lastSN))
        {
          IPAddress *ip=new IPAddress();
          *ip = lastIP;
          IPAddress *dns=new IPAddress();
          *dns = lastDNS;
          IPAddress *gw=new IPAddress();
          *gw = lastGW;
          IPAddress *sn=new IPAddress();
          *sn = lastSN;
          setNewStaticIPs(ip,dns,gw,sn);
          if(!connectWifi(wifiSSI.c_str(),wifiPW.c_str(),staticIP,staticDNS,staticGW,staticSN))
            serial.printf("%sUnable to connect to %s. :(%s",EOLNC,wifiSSI.c_str(),EOLNC);
          settingsChanged=true;
        }
      }
      else
      if(useDHCP)
      {
        if(c=='d')
          useDHCP=false;
      }
      else
      {
        switch(c)
        {
        case 'e':
          useDHCP=true;
          break;
        case 'i':
        case 'd': 
        case 'g':
        case 's':
          netOpt=c;
          currState=ZCFGMENU_SUBNET;
          break;
        default:
          serial.printf("%sInvalid option '%s'.%s%s",EOLNC,cmd.c_str(),EOLNC,EOLNC);
          break;
        }
      }
      showMenu=true;
      break;
    }
    case ZCFGMENU_NOTES:
    {
      if(cmd.length()>0)
        lastNotes=cmd;
      currState=ZCFGMENU_OPTIONS;
      showMenu=true; // re-show the menu
      break;
    }
    case ZCFGMENU_OPTIONS:
    {
      if(cmd.length()==0)
      {
        PhoneBookEntry *entry = PhoneBookEntry::findPhonebookEntry(lastNumber);
        bool wasUpdate = (entry != null);
        if(entry != null)
          delete entry;
        entry = new PhoneBookEntry(lastNumber,lastAddress.c_str(),lastOptions.c_str(),lastNotes.c_str());
        (void)entry;
        if(!PhoneBookEntry::savePhonebook())
        {
          PhoneBookEntry::loadPhonebook();
          serial.printf("%sFailed to save phonebook entry.%s%s",EOLNC,EOLNC,EOLNC);
        }
        else
        {
          if(wasUpdate)
            serial.printf("%sPhonebook entry updated.%s%s",EOLNC,EOLNC,EOLNC);
          else
            serial.printf("%sPhonebook entry added.%s%s",EOLNC,EOLNC,EOLNC);
          currState=ZCFGMENU_MAIN;
        }
      }
      else
      {
        ConnSettings flags(lastOptions.c_str());
        switch(c)
        {
          case 'p': 
            flags.petscii=!flags.petscii;
            break;
          case 't': 
            flags.telnet=!flags.telnet;
            break;
          case 'e': 
            flags.echo=!flags.echo;
            break;
          case 'f':
            if(flags.xonxoff)
            {
              flags.xonxoff=false;
              flags.rtscts=true; 
            }
            else
            if(flags.rtscts)
              flags.rtscts=false;
            else
              flags.xonxoff=true;
            break;
          case 's': 
            flags.secure=!flags.secure;
            break;
          default:
            serial.printf("%sInvalid toggle option '%s'.%s%s",EOLNC,cmd.c_str(),EOLNC,EOLNC);
            break;
        }
        lastOptions = flags.getFlagString();
      }
      showMenu=true; // re-show the menu
      break;
    }
    case ZCFGMENU_WIMENU:
    {
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_MAIN;
        showMenu=true;
      }
      else
      {
        int num=atoi(cmd.c_str());
        if((num<=0)||(num>lastNumNetworks))
            serial.printf("%sInvalid number.  Try again.%s",EOLNC,EOLNC);
        else
        if(WiFi.encryptionType(num-1) == ENC_TYPE_NONE)
        {
          if(!connectWifi(WiFi.SSID(num-1).c_str(),"",null,null,null,null))
          {
            serial.printf("%sUnable to connect to %s. :(%s",EOLNC,WiFi.SSID(num-1).c_str(),EOLNC);
          }
          else
          {
            wifiSSI=WiFi.SSID(num-1);
            wifiPW="";
            settingsChanged=true;
            serial.printf("%sConnected!%s",EOLNC,EOLNC);
            currState=ZCFGMENU_NETMENU;
          }
          showMenu=true;
        }
        else
        {
          lastNumber=num-1;
          currState=ZCFGMENU_WIFIPW;
          showMenu=true;
        }
      }
      break;
    }
    case ZCFGMENU_NEWHOST:
      if(cmd.length()==0)
        currState=ZCFGMENU_WIMENU;
      else
      {
        hostname=cmd;
        hostname.replace(',','.');
        if((wifiSSI.length() > 0) && (WiFi.status()==WL_CONNECTED))
        {
            if(!connectWifi(wifiSSI.c_str(),wifiPW.c_str(),staticIP,staticDNS,staticGW,staticSN))
              serial.printf("%sUnable to connect to %s. :(%s",EOLNC,wifiSSI.c_str(),EOLNC);
            settingsChanged=true;
        }
        currState=ZCFGMENU_MAIN;
        showMenu=true;
      }
      break;
    case ZCFGMENU_NEWPRINT:
      if(cmd.length()>0)
      {
        if(!printMode.testPrinterSpec(cmd.c_str(),cmd.length(),commandMode.serial.isPetsciiMode()))
        {
          serial.printf("%sBad format. Try ?:<host>:<port>/<path>.%s",EOLNC,EOLNC);
          serial.printf("? = A)scii P)etscii or R)aw.%s",EOLNC);
          serial.printf("Example: R:192.168.1.71:631/ipp/printer%s",EOLNC);
        }
        else
        {
          printMode.setLastPrinterSpec(cmd.c_str());
          settingsChanged=true;
        }
      }
      currState=ZCFGMENU_MAIN;
      showMenu=true;
      break;
    case ZCFGMENU_WIFIPW:
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_WIMENU;
        showMenu=true;
      }
      else
      {
          for(int i=0;i<500;i++)
          {
            if(serial.isSerialOut())
              serialOutDeque();
            delay(1);
          }
          if(!connectWifi(WiFi.SSID(lastNumber).c_str(),cmd.c_str(),null,null,null,null))
            serial.printf("%sUnable to connect to %s.%s",EOLNC,WiFi.SSID(lastNumber).c_str(),EOLNC);
          else
          {
            //setNewStaticIPs(null,null,null,null);
            useDHCP=(staticIP==null);
            lastIP=(staticIP != null)?*staticIP:WiFi.localIP();
            lastDNS=(staticDNS != null)?*staticDNS:IPAddress(192,168,0,1);
            lastGW=(staticGW != null)?*staticGW:IPAddress(192,168,0,1);
            lastSN=(staticSN != null)?*staticSN:IPAddress(255,255,255,0);
            wifiSSI=WiFi.SSID(lastNumber);
            wifiPW=cmd;
            settingsChanged=true;
            currState=ZCFGMENU_NETMENU;
          }
          showMenu=true;
      }
      break;
    case ZCFGMENU_FLOW:
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_WIMENU;
        showMenu=true;
      }
      else
      {
        currState=ZCFGMENU_MAIN;
        showMenu=true;
        if(c=='x')
          commandMode.serial.setFlowControlType(FCT_NORMAL);
        else
        if(c=='r')
          commandMode.serial.setFlowControlType(FCT_RTSCTS);
        else
        if(c=='d')
          commandMode.serial.setFlowControlType(FCT_DISABLED);
        else
        {
          serial.printf("%sUnknown flow control type '%s'.  Try again.%s",EOLNC,cmd.c_str(),EOLNC);
          currState=ZCFGMENU_FLOW;
        }
        settingsChanged = settingsChanged || (currState ==ZCFGMENU_MAIN);
        serial.setFlowControlType(commandMode.serial.getFlowControlType());
        serial.setXON(true);
      }
      break;
#if INCLUDE_WEBSERVER
    case ZCFGMENU_WEBMENU:
    {
      if(cmd.length()==0)
        currState=ZCFGMENU_MAIN;
      else
      {
        switch(c)
        {
        case 'e':
          if(webPortConflicts(webPortDraft,true))
          {
            serial.printf("%sPort %d is already in use by a BBS listener.%s%s",EOLNC,webPortDraft,EOLNC,EOLNC);
          }
          else
          {
            webEnabledDraft=true;
            settingsChanged=true;
          }
          break;
        case 'd':
          webEnabledDraft=false;
          settingsChanged=true;
          break;
        case 'p':
        case 'o':
          currState=ZCFGMENU_WEBPORT;
          break;
        case 's':
        case 'w':
        case 'c':
          currState=ZCFGMENU_WEBPW;
          commandMode.webPassPrompt=true;
          break;
        default:
          serial.printf("%sInvalid option '%s'.%s%s",EOLNC,cmd.c_str(),EOLNC,EOLNC);
          break;
        }
      }
      showMenu=true;
      break;
    }
    case ZCFGMENU_WEBPORT:
    {
      if(cmd.length()==0)
      {
        currState=ZCFGMENU_WEBMENU;
        showMenu=true;
        break;
      }
      int newPort=0;
      if(!ZWebServer::parsePortString(cmd,newPort))
        serial.printf("%sInvalid port. Enter a number from 1 to 65535.%s",EOLNC,EOLNC);
      else
      if(webPortConflicts(newPort,true))
        serial.printf("%sPort %d is already in use by a BBS listener.%s%s",EOLNC,newPort,EOLNC,EOLNC);
      else
      {
        webPortDraft=newPort;
        settingsChanged=true;
        currState=ZCFGMENU_WEBMENU;
      }
      showMenu=true;
      break;
    }
    case ZCFGMENU_WEBPW:
    {
      currState=ZCFGMENU_WEBMENU;
      showMenu=true;
      break;
    }
#endif
  }
}

void ZConfig::loop()
{
  if(showMenu)
  {
    showMenu=false;
    switch(currState)
    {
      case ZCFGMENU_MAIN:
      {
        serial.printf("%sMain Menu%s",EOLNC,EOLNC);
        serial.printf("[HOST] name: %s%s",hostname.c_str(),EOLNC);
        serial.printf("[WIFI] connection: %s%s",(WiFi.status() == WL_CONNECTED)?wifiSSI.c_str():"Not connected",EOLNC);
        String flowName;
        switch(commandMode.serial.getFlowControlType())
        {
          case FCT_NORMAL:
            flowName = "XON/XOFF";
            break;
          case FCT_RTSCTS:
            flowName = "RTS/CTS";
            break;
          case FCT_DISABLED:
            flowName = "DISABLED";
            break;
          default:
            flowName = "OTHER";
            break;
        }
        String bbsMode = "DISABLED";
        if(newListen)
        {
          bbsMode = "Port ";
          bbsMode += serverSpec.port;
        }
        serial.printf("[FLOW] control: %s%s",flowName.c_str(),EOLNC);
        serial.printf("[ECHO] keystrokes: %s%s",savedEcho?"ON":"OFF",EOLNC);
        serial.printf("[BBS] host: %s%s",bbsMode.c_str(),EOLNC);
#if INCLUDE_WEBSERVER
        if(webEnabledDraft)
          serial.printf("[SERVER] web: ON (port %d)%s",webPortDraft,EOLNC);
        else
          serial.printf("[SERVER] web: OFF%s",EOLNC);
#endif
        serial.printf("[PRINT] spec: %s%s",printMode.getLastPrinterSpec(),EOLNC);
        serial.printf("[PETSCII] translation: %s%s",commandMode.serial.isPetsciiMode()?"ON":"OFF",EOLNC);
        serial.printf("[ADD] new phonebook entry%s",EOLNC);
        PhoneBookEntry *p = phonebook;
        if(p != null)
        {
          serial.printf("Phonebook entries:%s",EOLNC);
          while(p != null)
          {
            if(strlen(p->notes)>0)
              serial.printf("  [%lu] %s (%s)%s",p->number, p->address, p->notes, EOLNC);
            else
              serial.printf("  [%lu] %s%s",p->number, p->address, EOLNC);
            p=p->next;
          }
        }
        serial.printf("%sEnter command or entry or ENTER to exit: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_NUM:
        serial.printf("%sEnter a new fake phone number (digits ONLY)%s: ",EOLNC,EOLNC);
        break;
      case ZCFGMENU_NEWPORT:
        serial.printf("%sEnter a port number to listen on%s: ",EOLNC,EOLNC);
        break;
      case ZCFGMENU_ADDRESS:
      {
        PhoneBookEntry *lastEntry = PhoneBookEntry::findPhonebookEntry(lastNumber);
        if(lastEntry == null)
          serial.printf("%sEnter hostname:port, or user:pass@hostname:port for SSH%s: ",EOLNC,EOLNC);
        else
          serial.printf("%sModify address, or enter DELETE (%s)%s: ",EOLNC,lastAddress.c_str(),EOLNC);
        break;
      }
      case ZCFGMENU_OPTIONS:
      {
        ConnSettings flags(lastOptions.c_str());
        serial.printf("%sConnection Options:%s",EOLNC,EOLNC);
        serial.printf("[PETSCII] Translation: %s%s",flags.petscii?"ON":"OFF",EOLNC);
        serial.printf("[TELNET] Translation: %s%s",flags.telnet?"ON":"OFF",EOLNC);
        serial.printf("[ECHO]: %s%s",flags.echo?"ON":"OFF",EOLNC);
        serial.printf("[FLOW] Control: %s%s",flags.xonxoff?"XON/XOFF":flags.rtscts?"RTS/CTS":"DISABLED",EOLNC);
        serial.printf("[SSH/SSL] Security: %s%s",flags.secure?"ON":"OFF",EOLNC);
        serial.printf("%sEnter option to toggle or ENTER to exit%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_NOTES:
      {
        serial.printf("%sEnter some notes for this entry (%s)%s: ",EOLNC,lastNotes.c_str(),EOLNC);
        break;
      }
      case ZCFGMENU_BBSMENU:
      {
        serial.printf("%sBBS host settings:%s",EOLNC,EOLNC);
        if(newListen)
        {
          ConnSettings flags(serverSpec.flagsBitmap);
          serial.printf("%s[HOST] Listener Port: %d%s",EOLNC,serverSpec.port,EOLNC);
          serial.printf("[PETSCII] Translation: %s%s",flags.petscii?"ON":"OFF",EOLNC);
          serial.printf("[TELNET] Translation: %s%s",flags.telnet?"ON":"OFF",EOLNC);
          serial.printf("[ECHO]: %s%s",flags.echo?"ON":"OFF",EOLNC);
          serial.printf("[FLOW] Control: %s%s",flags.xonxoff?"XON/XOFF":flags.rtscts?"RTS/CTS":"DISABLED",EOLNC);
          serial.printf("[DISABLE] BBS host listener%s",EOLNC);
        }
        else
          serial.printf("%s[ENABLE] BBS host listener%s",EOLNC,EOLNC);
        serial.printf("%sEnter option to toggle or ENTER to exit%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_SUBNET:
      {
        String str;
        switch(netOpt)
        {
        case 'i':
        {
          ConnSettings::IPtoStr(&lastIP,str);
          serial.printf("%sIP Address (%s)%s: %s",EOLNC,str.c_str(),EOLNC,EOLNC);
          break;
        }
        case 'g':
        {
          ConnSettings::IPtoStr(&lastGW,str);
          serial.printf("%sGateway Address (%s)%s: %s",EOLNC,str.c_str(),EOLNC,EOLNC);
          break;
        }
        case 's':
        {
          ConnSettings::IPtoStr(&lastSN,str);
          serial.printf("%sSubnet Mask Address (%s)%s: %s",EOLNC,str.c_str(),EOLNC,EOLNC);
          break;
        }
        case 'd':
        {
          ConnSettings::IPtoStr(&lastDNS,str);
          serial.printf("%sDNS Address (%s)%s: %s",EOLNC,str.c_str(),EOLNC,EOLNC);
          break;
        }
        }
        break;
      }
      case ZCFGMENU_NETMENU:
      {
        serial.printf("%sNetwork settings:%s",EOLNC,EOLNC);
        if(!useDHCP)
        {
          String str;
          serial.printf("%sDHCP is OFF (static IP)%s",EOLNC,EOLNC);
          ConnSettings::IPtoStr(&lastIP,str);
          serial.printf("[IP]: %s%s",str.c_str(),EOLNC);
          ConnSettings::IPtoStr(&lastSN,str);
          serial.printf("[SUBNET]: %s%s",str.c_str(),EOLNC);
          ConnSettings::IPtoStr(&lastGW,str);
          serial.printf("[GATEWAY]: %s%s",str.c_str(),EOLNC);
          ConnSettings::IPtoStr(&lastDNS,str);
          serial.printf("[DNS]: %s%s",str.c_str(),EOLNC);
          serial.printf("[ENABLE] Use DHCP (automatic IP)%s",EOLNC);
        }
        else
        {
          serial.printf("%sDHCP is ON (automatic IP)%s",EOLNC,EOLNC);
          serial.printf("[DISABLE] Switch to static IP%s",EOLNC);
        }
        serial.printf("%sEnter name in [BRACKETS] or ENTER%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_WIMENU:
      {
        int n = WiFi.scanNetworks();
        if(n>20)
          n=20;
        serial.printf("%sWiFi Networks:%s",EOLNC,EOLNC);
        lastNumNetworks=n;
        for (int i = 0; i < n; ++i)
        {
          serial.printf("[%d] ",(i+1));
          serial.prints(WiFi.SSID(i).c_str());
          serial.prints(" (");
          serial.printi(WiFi.RSSI(i));
          serial.prints(")");
          serial.prints((WiFi.encryptionType(i) == ENC_TYPE_NONE)?" ":"*");
          serial.prints(EOLN.c_str());
          serial.flush();
          delay(10);
        }
        serial.printf("%sEnter number to connect, or ENTER: ",EOLNC);
        break;
      }
      case ZCFGMENU_NEWHOST:
      {
        serial.printf("%sEnter a new hostname: ",EOLNC);
        break;
      }
      case ZCFGMENU_NEWPRINT:
      {
        serial.printf("%sEnter ipp printer spec (?:<host>:<port>/path)%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_WIFIPW:
      {
        serial.printf("%sEnter your WiFi Password: ",EOLNC);
        break;
      }
      case ZCFGMENU_FLOW:
      {
        serial.printf("%sEnter RTS/CTS, XON/XOFF, or DISABLE flow control%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_WICONFIRM:
      {
        serial.printf("%sYour settings changed. Save (y/N)?",EOLNC);
        break;
      }
#if INCLUDE_WEBSERVER
      case ZCFGMENU_WEBMENU:
      {
        serial.printf("%sWeb server settings:%s",EOLNC,EOLNC);
        if(webEnabledDraft)
          serial.printf("[DISABLE] web server%s",EOLNC);
        else
          serial.printf("[ENABLE] web server%s",EOLNC);
        serial.printf("[PORT] TCP port: %d%s",webPortDraft,EOLNC);
        bool passSet = webPasswordChanged ? webPasswordSetDraft : (commandMode.webPasswordHash.length()>0);
        serial.printf("[PASSWORD] web: %s%s",passSet?"SET":"NONE",EOLNC);
        serial.printf("%sEnter option (e/d, p, s) or ENTER to exit%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_WEBPORT:
      {
        serial.printf("%sEnter a TCP port number (1-65535)%s: ",EOLNC,EOLNC);
        break;
      }
      case ZCFGMENU_WEBPW:
      {
        serial.printf("%sEnter web password (blank keeps current, '-' clears)%s: ",EOLNC,EOLNC);
        break;
      }
#endif
    }
  }
#if INCLUDE_WEBSERVER
  if((currState != ZCFGMENU_WEBPW) && checkPlusPlusPlusEscape())
#else
  if(checkPlusPlusPlusEscape())
#endif
  {
    switchBackToCommandMode();
  }
  else
  if(serial.isSerialOut())
  {
    serialOutDeque();
  }
  logFileLoop();
}

