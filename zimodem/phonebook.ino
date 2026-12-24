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

static bool verifyZPhonebookFile(const char *path, int expected);
static bool zFilesEqual(const char *pathA, const char *pathB);
static bool copyZPhonebookFile(const char *src, const char *dst);
static bool restoreZPhonebookFile(const char *srcPath, const char *destPath);

PhoneBookEntry::PhoneBookEntry(unsigned long phnum, const char *addr, const char *mod, const char *note)
{
  number=phnum;
  address = new char[strlen(addr)+1];
  strcpy((char *)address,addr);
  modifiers = new char[strlen(mod)+1];
  strcpy((char *)modifiers,mod);
  notes = new char[strlen(note)+1];
  strcpy((char *)notes,note);
  
  if(phonebook == null)
  {
    phonebook = this;
    return;
  }
  PhoneBookEntry *last = phonebook;
  if(last->number > number)
  {
    phonebook = this;
    next = last;
    return;
  }
  while(last->next != null)
  {
    if(last->next->number > number)
    {
      next = last->next;
      last->next = this;
      return;
    }
    last = last->next;
  }
  last->next = this;
}

PhoneBookEntry::~PhoneBookEntry()
{
  if(phonebook == this)
    phonebook = next;
  else
  {
    PhoneBookEntry *last = phonebook;
    while((last != null) && (last->next != this)) // don't change this!
      last = last->next;
    if(last != null)
      last->next = next;
  }
  freeCharArray((char **)&address);
  freeCharArray((char **)&modifiers);
  freeCharArray((char **)&notes);
  next=null;
}

void PhoneBookEntry::loadPhonebook()
{
  clearPhonebook();
  const char *destPath = "/zphonebook.txt";
  const char *oldPath = "/zphonebook.old";
  const char *backupPath = "/zphonebook.bak";
  const char *pbPath = null;
  if(SPIFFS.exists(destPath))
    pbPath = destPath;
  else
  if(SPIFFS.exists(oldPath))
    pbPath = oldPath;
  else
  if(SPIFFS.exists(backupPath))
    pbPath = backupPath;
  bool loadedOk = false;
  if(pbPath != null)
  {
    File f = SPIFFS.open(pbPath, "r");
    if(f)
    {
      loadedOk = true;
      while(f.available()>0)
      {
        String str="";
        char c=f.read();
        while((c != '\n') && (f.available()>0))
        {
          str += c;
          c=f.read();
        }
        if(c != '\n')
          str += c;
        int argn=0;
        String configArguments[4];
        for(int i=0;i<4;i++)
          configArguments[i]="";
        for(int i=0;i<str.length();i++)
        {
          if((str[i]==',')&&(argn<=2))
            argn++;
          else
            configArguments[argn] += str[i];
        }
        PhoneBookEntry *phb = new PhoneBookEntry(atol(configArguments[0].c_str()),configArguments[1].c_str(),configArguments[2].c_str(),configArguments[3].c_str());
        (void)phb;
      }
      f.close();
    }
  }
  if(loadedOk && (pbPath != null) && (strcmp(pbPath, destPath) != 0))
    restoreZPhonebookFile(pbPath, destPath);
}

void PhoneBookEntry::removePhonebookFiles()
{
  if(SPIFFS.exists("/zphonebook.txt"))
    SPIFFS.remove("/zphonebook.txt");
  if(SPIFFS.exists("/zphonebook.tmp"))
    SPIFFS.remove("/zphonebook.tmp");
  if(SPIFFS.exists("/zphonebook.bak"))
    SPIFFS.remove("/zphonebook.bak");
  if(SPIFFS.exists("/zphonebook.old"))
    SPIFFS.remove("/zphonebook.old");
  delay(50);
}

bool PhoneBookEntry::checkPhonebookEntry(String cmd)
{
    const char *vbuf=(char *)cmd.c_str();
    bool error = false;
    for(char *cptr=(char *)vbuf;*cptr!=0;cptr++)
    {
      if(strchr("0123456789",*cptr) == 0)
      {
        error = true;
        break;
      }
    }
    if(error || (strlen((char *)vbuf)>9))
      return false;
    return true;
}

PhoneBookEntry *PhoneBookEntry::findPhonebookEntry(long number)
{
  PhoneBookEntry *p = phonebook;
  while(p != null)
  {
    if(p->number == number)
      return p;
    p=p->next;
  }
  return null;
}

PhoneBookEntry *PhoneBookEntry::findPhonebookEntry(String number)
{
  if(!checkPhonebookEntry(number))
    return null;
  return findPhonebookEntry(atol(number.c_str()));
}

void PhoneBookEntry::clearPhonebook()
{
  PhoneBookEntry *phb = phonebook;
  while(phonebook != null)
    delete phonebook;
}

static bool verifyZPhonebookFile(const char *path, int expected)
{
  if(!SPIFFS.exists(path))
    return false;
  File rf = SPIFFS.open(path, "r");
  if(!rf)
    return false;
  int lines=0;
  bool ok=true;
  while((rf.available()>0) && ok)
  {
    String str="";
    char c=(char)rf.read();
    while((c != '\n') && (rf.available()>0))
    {
      str += c;
      c=(char)rf.read();
    }
    if(c != '\n')
      str += c;
    if(str.length()==0)
    {
      ok=false;
      break;
    }
    int argn=0;
    for(int i=0;i<str.length();i++)
    {
      if(str[i]==',')
      {
        if(argn<=2)
          argn++;
      }
    }
    if(argn!=3)
    {
      ok=false;
      break;
    }
    lines++;
  }
  rf.close();
  if(!ok)
    return false;
  return lines == expected;
}

static bool zFilesEqual(const char *pathA, const char *pathB)
{
  File a = SPIFFS.open(pathA, "r");
  if(!a)
    return false;
  File b = SPIFFS.open(pathB, "r");
  if(!b)
  {
    a.close();
    return false;
  }
  if(a.size() != b.size())
  {
    a.close();
    b.close();
    return false;
  }
  uint8_t ba[128];
  uint8_t bb[128];
  bool ok = true;
  while(true)
  {
    int na = a.read(ba, sizeof(ba));
    int nb = b.read(bb, sizeof(bb));
    if((na < 0) || (nb < 0))
    {
      ok = false;
      break;
    }
    if(na != nb)
    {
      ok = false;
      break;
    }
    if(na == 0)
    {
      if((a.available() > 0) || (b.available() > 0))
        ok = false;
      break;
    }
    if(memcmp(ba, bb, (size_t)na) != 0)
    {
      ok = false;
      break;
    }
  }
  a.close();
  b.close();
  return ok;
}

static bool copyZPhonebookFile(const char *src, const char *dst)
{
  File in = SPIFFS.open(src, "r");
  if(!in)
    return false;
  size_t srcSize = in.size();
  if(SPIFFS.exists(dst))
    SPIFFS.remove(dst);
  File out = SPIFFS.open(dst, "w");
  if(!out)
  {
    in.close();
    return false;
  }
  uint8_t buf[128];
  size_t total = 0;
  bool ok = true;
  while(true)
  {
    int n = in.read(buf, sizeof(buf));
    if(n > 0)
    {
      if(out.write(buf, n) != (size_t)n)
      {
        ok = false;
        break;
      }
      total += (size_t)n;
      continue;
    }
    if(n == 0)
    {
      if(in.available() > 0)
        ok = false;
      break;
    }
    ok = false;
    break;
  }
  in.close();
  out.close();
  if(!ok || (total != srcSize))
  {
    SPIFFS.remove(dst);
    return false;
  }
  if(!zFilesEqual(src, dst))
  {
    SPIFFS.remove(dst);
    return false;
  }
  return true;
}

static bool restoreZPhonebookFile(const char *srcPath, const char *destPath)
{
  if(!SPIFFS.exists(srcPath))
    return false;
  if(SPIFFS.exists(destPath))
  {
    SPIFFS.remove(destPath);
    delay(50);
  }
  if(SPIFFS.rename(srcPath, destPath))
    return SPIFFS.exists(destPath);
  delay(50);
  if(SPIFFS.rename(srcPath, destPath))
    return SPIFFS.exists(destPath);
  if(copyZPhonebookFile(srcPath, destPath))
  {
    SPIFFS.remove(srcPath);
    return true;
  }
  return false;
}

bool PhoneBookEntry::savePhonebook()
{
  const char *destPath = "/zphonebook.txt";
  const char *tempPath = "/zphonebook.tmp";
  const char *backupPath = "/zphonebook.bak";
  const char *oldPath = "/zphonebook.old";

  if(SPIFFS.exists(tempPath))
    SPIFFS.remove(tempPath);
  delay(100);
  File f = SPIFFS.open(tempPath, "w");
  if(!f)
    return false;
  int expected=0;
  PhoneBookEntry *phb=phonebook;
  bool writeOk=true;
  while(phb != null)
  {
    int wrote = f.printf("%ul,%s,%s,%s\n",phb->number,phb->address,phb->modifiers,phb->notes);
    if(wrote <= 0)
    {
      writeOk=false;
      break;
    }
    phb = phb->next;
    expected++;
  }
  f.close();
  delay(100);
  if(!writeOk)
  {
    SPIFFS.remove(tempPath);
    return false;
  }
  if(!verifyZPhonebookFile(tempPath, expected))
  {
    SPIFFS.remove(tempPath);
    return false;
  }

  bool hadMain = SPIFFS.exists(destPath);
  if(hadMain && SPIFFS.exists(oldPath))
  {
    SPIFFS.remove(oldPath);
    delay(50);
  }
  if(hadMain)
  {
    if(!SPIFFS.rename(destPath, oldPath))
    {
      SPIFFS.remove(tempPath);
      return false;
    }
    delay(50);
  }
  if(!SPIFFS.rename(tempPath, destPath))
  {
    if(hadMain)
      restoreZPhonebookFile(oldPath, destPath);
    SPIFFS.remove(tempPath);
    return false;
  }
  delay(100);
  if(!verifyZPhonebookFile(destPath, expected))
  {
    SPIFFS.remove(destPath);
    if(hadMain)
      restoreZPhonebookFile(oldPath, destPath);
    return false;
  }
  if(SPIFFS.exists(oldPath))
    SPIFFS.remove(oldPath);
  if(SPIFFS.exists(backupPath))
    SPIFFS.remove(backupPath);
  return true;
}
