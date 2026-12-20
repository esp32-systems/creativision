#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      control.py
#       Purpose :   Control the CreatiVision emulator (on the board, or the runtime) from
#                   the PC.
#       Date :      20th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       It talks to the control part (library/control) over the board's USB-C port, or the
#       runtime's TCP port (build/crvision -control). The board's log is off while it does.
#
#       The machine options are the emulator's own command line options (apps/crvision/help.txt):
#
#           control.py -cart "police jump.rom"
#
#       uploads the files they name to the storage (SD card), and has the emulator load them
#       and start, as build/crvision -cart ... would. The two are
#       KEPT IN SYNC : an option added to or changed in one is added to or changed in the
#       other (MACHINE_OPTIONS below, and help.txt).
#
#       Files on the storage can be listed, copied both ways, renamed and deleted ; the
#       display saved ; the CPU's registers and memory read and changed.
#
#       Run with no arguments, or -h, for the commands. Needs pyserial for the board.
#
# *******************************************************************************************
# *******************************************************************************************

import argparse,os,socket,sys,time

DEFAULT_PORT = "COM3" if os.name == "nt" else "/dev/ttyACM0"
RUNTIME_PORT = "tcp:localhost:6565"
CHUNK = 4096                                                                    # Bytes a command carries

#
#       The emulator's options that set up the machine (apps/crvision/help.txt, and main.c's
#       valueOptions and flagOptions, which it keeps on the storage for the board's next
#       start) : the option, whether its value is a file to upload, and its help. The others
#       in help.txt (-frames, -trace, -sound, -canvas, -memdump, -key, -random, -check) and
#       the runtime's own are for tests on the PC running it, so they have no meaning here.
#
MACHINE_OPTIONS = [
    ("-bios",True,"the BIOS (2048 bytes) ; bios.rom on the storage if not given, else the one built in"),
    ("-cart",True,"the cartridge (.rom, its type from its size : 4K 6K 8K 10K 12K 16K 18K) ; cart.rom on the storage if not given, else none"),
    ("-fast",None,"run flat out, not at 2MHz"),
    ("-ntsc",None,"NTSC timing (262 lines, 59.92 frames a second), not PAL (313, 50.16)"),
    ("-nostartreset",None,"do not press Reset once the BIOS has run (it is pressed by default, so the game goes to its start screen, not its demo ; then a key starts it)"),
]

class ControlError(Exception):
    pass

# *******************************************************************************************
#
#                               The link to the board or runtime
#
# *******************************************************************************************

class Link:
    def __init__(self,port,verbose = False):
        self.verbose = verbose
        self.buffer = b""
        if port.startswith("tcp:"):
            host,number = port[4:].rsplit(":",1)
            try:
                self.socket = socket.create_connection((host,int(number)),timeout = 5)
            except OSError as e:
                raise ControlError("Can't connect to {0} : is the runtime running with -control ? ({1})".format(port,e))
            self.socket.setsockopt(socket.IPPROTO_TCP,socket.TCP_NODELAY,1)
            self.serial = None
        else:
            try:
                import serial
            except ImportError:
                raise ControlError("pyserial is needed for the board : pip install pyserial")
            try:
                self.serial = serial.Serial(port,115200,timeout = 0.1)
            except serial.SerialException as e:
                raise ControlError("Can't open {0} ({1})".format(port,e))
            self.socket = None
        self._Start()

    def _Send(self,data):
        if self.socket is not None:
            self.socket.sendall(data)
        else:
            self.serial.write(data)

    def _Receive(self):
        if self.socket is not None:
            self.socket.settimeout(0.1)
            try:
                data = self.socket.recv(65536)
                if data == b"":
                    raise ControlError("The connection was closed")
                return data
            except socket.timeout:
                return b""
        return self.serial.read(max(1,self.serial.in_waiting))

    def _ReadLine(self,timeout):
        end = time.time() + timeout
        while b"\n" not in self.buffer:
            if time.time() > end:
                raise ControlError("No reply")
            self.buffer += self._Receive()
        line,self.buffer = self.buffer.split(b"\n",1)
        return line.decode("latin-1").strip()

    #
    #       Start : HELLO, until it is answered, skipping any log text before it.
    #
    def _Start(self):
        for attempt in range(5):
            self._Send(b"\nHELLO\n")
            end = time.time() + 2
            while time.time() < end:
                try:
                    line = self._ReadLine(end - time.time())
                except ControlError:
                    break
                if line.startswith("OK CRVCONTROL"):
                    time.sleep(0.05)                                            # Anything after it : discard.
                    self.buffer = b""
                    self._Receive()
                    return
        raise ControlError("The emulator does not answer : is it running ?")

    #
    #       Send a command, return the reply after OK (or raise its error).
    #
    def Command(self,*words,timeout = 10):
        text = " ".join(str(w) for w in words)
        if self.verbose:
            print(">",text[:100],file = sys.stderr)
        self._Send(text.encode("latin-1") + b"\n")
        deadline = time.time() + timeout
        while True:                                                             # The board's log lines (its speed,
            reply = self._ReadLine(max(deadline - time.time(),0.1))             # every 10s) can come first : they
            if self.verbose:                                                    # are not the reply.
                print("<",reply[:100],file = sys.stderr)
            if reply.startswith("OK") or reply.startswith("ERR") or time.time() >= deadline:
                break
        if reply.startswith("ERR"):
            raise ControlError("{0} : {1}".format(words[0],reply[4:]))
        if not reply.startswith("OK"):
            raise ControlError("{0} : strange reply {1}".format(words[0],reply[:40]))
        return reply[3:]

    def Close(self):
        try:
            self.Command("BYE",timeout = 2)
        except Exception:
            pass
        if self.socket is not None:
            self.socket.close()
        else:
            self.serial.close()

def Hex(data):
    return data.hex().upper() if len(data) > 0 else ""

def Name(name):
    return Hex(name.encode("latin-1"))

# *******************************************************************************************
#
#                                   Files on the storage
#
# *******************************************************************************************

class Storage:
    def __init__(self,link):
        self.link = link

    def List(self,directory = "/"):
        reply = self.link.Command("DIR",Name(directory) or "2F")
        entries = []
        for item in reply.split(",") if reply != "" else []:
            kind,size,name = item.split(":",2)
            name = bytes.fromhex(name).decode("latin-1")
            if name not in (".",".."):
                entries.append((name,kind == "D",int(size,16)))
        return sorted(entries,key = lambda e: (not e[1],e[0].lower()))

    def Read(self,name,offset,count):
        return bytes.fromhex(self.link.Command("READ",Name(name),"{0:X}".format(offset),"{0:X}".format(count)))

    def ReadAll(self,name,progress = None):
        data = b""
        while True:
            part = self.Read(name,len(data),CHUNK)
            data += part
            if progress:
                progress(len(data))
            if len(part) < CHUNK:
                return data

    def Write(self,name,offset,data):
        self.link.Command("WRITE",Name(name),"{0:X}".format(offset),Hex(data))

    def WriteAll(self,name,data,progress = None):
        self.link.Command("CREATE",Name(name))
        for offset in range(0,len(data),CHUNK):
            self.Write(name,offset,data[offset:offset+CHUNK])
            if progress:
                progress(offset + len(data[offset:offset+CHUNK]))

    def Delete(self,name):
        self.link.Command("DELETE",Name(name))

    def Rename(self,old,new):
        self.link.Command("RENAME",Name(old),Name(new))

    def MakeDirectory(self,name):
        self.link.Command("MKDIR",Name(name))

# *******************************************************************************************
#
#                                           Commands
#
# *******************************************************************************************

def Progress(name,total):
    if total < CHUNK * 4 or not sys.stderr.isatty():
        return None
    def show(done):
        print("\r{0} : {1}%".format(name,done * 100 // max(1,total)),end = "",file = sys.stderr)
        if done >= total:
            print(file = sys.stderr)
    return show

def Number(text):
    text = text.strip().lower()
    if text.startswith("$"):
        return int(text[1:],16)
    if text.startswith("0x"):
        return int(text[2:],16)
    if text.startswith("#"):
        return int(text[1:])
    return int(text,16)

def Upload(storage,local):
    """A file to the storage, by its own name : the name it has there."""
    if not os.path.isfile(local):
        raise ControlError("No file {0}".format(local))
    name = os.path.basename(local)
    data = open(local,"rb").read()
    storage.WriteAll(name,data,Progress(name,len(data)))
    print("{0} : {1} bytes".format(name,len(data)))
    return name

def LoadMachine(link,args):
    """The machine options : the files uploaded, then LOAD, as the command line would."""
    storage = Storage(link)
    options = []
    for option,isFile,_ in MACHINE_OPTIONS:
        value = getattr(args,option[1:])
        if isFile is None:                                                      # A flag
            if value:
                options.append(option)
        elif value is not None:
            if isFile:
                name = Upload(storage,value)
                value = name
            options += [option,str(value)]
    link.Command("LOAD",Hex(b"".join(o.encode("latin-1") + b"\0" for o in options)),timeout = 20)
    print("Loaded : {0}".format(" ".join(options) if options else "(the defaults)"))

def Main():
    commands = """commands:
  ls [dir]                      list the storage (SD card)
  get <file> [local]            copy a file from the storage
  put <local> [file]            copy a file to the storage
  rm <file>                     delete a file, or an empty directory
  mv <old> <new>                rename a file
  mkdir <dir>                   make a directory

  status                        paused or running, and the frame count
  shot [local]                  the display, as a PPM file (default shot.ppm)
  regs [reg=value ...]          show the 65C02's registers, or change them (A X Y S PC P)
  peek <address> [count]        show memory as the CPU sees it (I/O, $1000-$3FFF, as $FF)
  poke <address> <byte> ...     change RAM, or the ROM's bytes (not I/O)
  key <key> [down|up]           press a key (as if typed : USB keyboard) : f1-f12, esc,
                                enter, tab, space, backspace, up, down, left, right,
                                pageup, pagedown, home, end, shift, ctrl, a-z, 0-9, or a
                                USB code ($43) ; down or up holds it or lets it go
  reset                         reset, with the same files
  pause, resume                 stop and start the emulation

Machine options (the emulator's own) upload the files they name and start them, before
any command : control.py -cart "police jump.rom" runs it.
Numbers are hex : $1000, 0x1000 and 1000 are the same ; #4096 is decimal."""
    parser = argparse.ArgumentParser(description = "Control the CreatiVision emulator, on the board or in the runtime.",
        formatter_class = argparse.RawDescriptionHelpFormatter,epilog = commands)
    parser.add_argument("--port",help = "the board's port (default {0}), or tcp:host:port".format(DEFAULT_PORT))
    parser.add_argument("-r","--runtime",action = "store_true",help = "the runtime (build/crvision -control), at " + RUNTIME_PORT)
    parser.add_argument("-v","--verbose",action = "store_true",help = "show the commands sent")
    machine = parser.add_argument_group("machine options (as build/crvision's)")
    for option,isFile,text in MACHINE_OPTIONS:
        if isFile is None:
            machine.add_argument(option,action = "store_true",help = text)
        else:
            machine.add_argument(option,metavar = "<file>" if isFile else "<n>",help = text)
    parser.add_argument("command",nargs = argparse.REMAINDER)
    args = parser.parse_args()
    load = any(getattr(args,o[1:]) not in (None,False) for o,_,_ in MACHINE_OPTIONS)
    if not args.command and not load:
        parser.print_help()
        return
    port = args.port or (RUNTIME_PORT if args.runtime else DEFAULT_PORT)
    link = Link(port,args.verbose)
    try:
        if load:
            LoadMachine(link,args)
        if args.command:
            Run(link,args.command)
    finally:
        link.Close()

KEY_NAMES = { "enter":0x28,"esc":0x29,"backspace":0x2A,"tab":0x2B,"space":0x2C,"minus":0x2D,"equal":0x2E,
              "home":0x4A,"pageup":0x4B,"end":0x4D,"pagedown":0x4E,"right":0x4F,"left":0x50,"down":0x51,"up":0x52,
              "ctrl":0xE0,"shift":0xE1,"alt":0xE2 }

def KeyCode(name):
    """A key's USB code, from its name."""
    n = name.lower()
    if n in KEY_NAMES:
        return KEY_NAMES[n]
    if len(n) == 1 and "a" <= n <= "z":
        return 0x04 + ord(n) - ord("a")
    if len(n) == 1 and "1" <= n <= "9":
        return 0x1E + ord(n) - ord("1")
    if n == "0":
        return 0x27
    if n.startswith("f") and n[1:].isdigit() and 1 <= int(n[1:]) <= 12:
        return 0x3A + int(n[1:]) - 1
    if n.startswith("$") or n.startswith("0x"):
        return Number(n) & 0xFF
    raise ControlError("No key {0}".format(name))

def Need(words,low,high,usage):
    if len(words) < low or len(words) > high:
        raise ControlError("usage : " + usage)

def Run(link,words):
    storage = Storage(link)
    command,words = words[0].lower(),words[1:]
    if command == "ls":
        Need(words,0,1,"ls [dir]")
        for name,isDirectory,size in storage.List(words[0] if words else "/"):
            print("{0:>10}  {1}".format("<dir>" if isDirectory else size,name + ("/" if isDirectory else "")))
    elif command == "get":
        Need(words,1,2,"get <file> [local]")
        local = words[1] if len(words) > 1 else os.path.basename(words[0])
        data = storage.ReadAll(words[0])
        open(local,"wb").write(data)
        print("{0} : {1} bytes".format(local,len(data)))
    elif command == "put":
        Need(words,1,2,"put <local> [file]")
        name = words[1] if len(words) > 1 else os.path.basename(words[0])
        data = open(words[0],"rb").read()
        storage.WriteAll(name,data,Progress(name,len(data)))
        print("{0} : {1} bytes".format(name,len(data)))
    elif command == "rm":
        Need(words,1,999,"rm <file> ...")
        for name in words:
            storage.Delete(name)
    elif command == "mv":
        Need(words,2,2,"mv <old> <new>")
        storage.Rename(words[0],words[1])
    elif command == "mkdir":
        Need(words,1,1,"mkdir <dir>")
        storage.MakeDirectory(words[0])
    elif command == "status":
        paused,frames = link.Command("STATUS").split()
        print("{0}, frame {1}".format("paused" if paused == "1" else "running",int(frames,16)))
    elif command == "shot":
        Need(words,0,1,"shot [local]")
        local = words[0] if words else "shot.ppm"
        link.Command("SHOT",Name("shot.ppm"),timeout = 20)
        data = storage.ReadAll("shot.ppm")
        storage.Delete("shot.ppm")
        open(local,"wb").write(data)
        print("{0} : {1} bytes".format(local,len(data)))
    elif command == "regs":
        for setting in words:
            if "=" not in setting:
                raise ControlError("usage : regs [reg=value ...]")
            reg,value = setting.split("=",1)
            link.Command("SETREG",reg.upper(),"{0:X}".format(Number(value)))
        a,x,y,s,pc,p = link.Command("REGS").split()
        flags = int(p,16)
        text = "".join(f if flags & (0x80 >> i) else "." for i,f in enumerate("NV-BDIZC"))
        print("A={0} X={1} Y={2} S={3} PC={4} P={5} {6}".format(a,x,y,s,pc,p,text))
    elif command == "peek":
        Need(words,1,2,"peek <address> [count]")
        address = Number(words[0])
        count = Number(words[1]) if len(words) > 1 else 0x80
        data = b""
        while len(data) < count:
            n = min(CHUNK,count - len(data))
            data += bytes.fromhex(link.Command("PEEK","{0:X}".format((address + len(data)) & 0xFFFF),"{0:X}".format(n)))
        for i in range(0,len(data),16):
            print("{0:04X}  {1}".format((address + i) & 0xFFFF," ".join("{0:02X}".format(b) for b in data[i:i+16])))
    elif command == "poke":
        Need(words,2,999,"poke <address> <byte> ...")
        data = bytes(Number(w) & 0xFF for w in words[1:])
        link.Command("POKE","{0:X}".format(Number(words[0])),Hex(data))
    elif command == "key":
        Need(words,1,2,"key <key> [down|up]")
        code = KeyCode(words[0])
        how = words[1].lower() if len(words) > 1 else "tap"
        if how in ("down","tap"):
            link.Command("KEY","{0:X}".format(code),"1")
        if how == "tap":
            time.sleep(0.15)
        if how in ("up","tap"):
            link.Command("KEY","{0:X}".format(code),"0")
    elif command == "reset":
        link.Command("RESET",timeout = 20)
    elif command == "pause":
        link.Command("PAUSE")
    elif command == "resume":
        link.Command("RESUME")
    else:
        raise ControlError("Unknown command {0} (-h for the commands)".format(command))

if __name__ == "__main__":
    try:
        Main()
    except ControlError as e:
        print("Error : {0}".format(e),file = sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        sys.exit(1)
