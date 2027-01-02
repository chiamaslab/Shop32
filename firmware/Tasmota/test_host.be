# Run in the host Berry interpreter only, with this directory as the cwd.
# No network, pin, file writes, or hardware accesses.
import introspect
import global
var pins = {}
var ever_high = false
var funcs = {}
var gp = module("gpio")
gp.OUTPUT = 3
gp.INPUT_PULLUP = 5
gp.get_pin_type = / pin -> funcs.find(pin,0)
gp.get_pin_type_index = / pin -> 0
gp.pin_mode = def(pin,mode) assert(mode == 3 || mode == 5) end
gp.digital_write = def(pin,n)
  if n == 1 ever_high = true end
  pins[pin] = n
end
gp.digital_read = / pin -> pins.find(pin,1)
introspect.setmodule("gpio",gp)

class MockBus
  var reg, tx, packet, screen, missing, corrupt, nak, ready, writes
  var settling, elapsed_us, wake_reads, broken, fault
  def init()
    self.reg = {64:bytes(256).resize(256),65:bytes(256).resize(256)}
    # Model PCA power-up register values rather than starting awake.
    self.elapsed_us = 0
    self.settling = {}
    self.wake_reads = {64:0,65:0}
    for a : 64..65
      self.reg[a][0] = 0x11  # SLEEP and ALLCALL
      self.reg[a][1] = 0x04  # disabled LOW
      self.reg[a][254] = 0x1E
    end
    self.screen = []
    self.ready = true
    self.writes = 0
  end
  def enabled() return self.ready end
  def detect(addr) return self.missing != addr end
  def write(a,r,val,n)
    if self.nak == a || self.missing == a return false end
    if a == self.broken && r == 1 && self.fault == "mode2" return false end
    if r == 0 && val == 0x20
      if a == self.broken && self.fault == "nack" return false end
      if a == self.broken && self.fault == "throw" raise "i2c", "simulated error" end
      if self.reg[a][1] != 5 return false end
      self.settling[a] = self.elapsed_us + 500
    end
    self.writes += 1
    for i : 0..n-1 self.reg[a][r+i] = (val >> ((n-i-1)*8)) & 255 end
    return true
  end
  def read(a,r,n)
    if self.missing == a return nil end
    if r == 0 && n == 2
      if self.elapsed_us < self.settling.find(a,0) return nil end
      if a == self.broken && self.fault == "mismatch" return 0x1105 end
      self.wake_reads[a] += 1
    end
    var v = 0
    for i : 0..n-1 v = (v << 8) | self.reg[a][r+i] end
    return self.corrupt == r ? v+1 : v
  end
  def _begin_transmission(a)
    assert(a == 0x3C)
    self.packet = []
  end
  def _write(b) self.packet.push(b) end
  def _end_transmission()
    assert(size(self.packet) == 2)
    assert(self.packet[0] == 0 || self.packet[0] == 0x40)
    assert(size(self.packet[1]) <= 31)
    self.screen.push(self.packet)
    return self.nak == 0x3C ? 2 : 0
  end
end

class MockTasmota
  var wire1, name, now, commands, driver, conflict, reply
  def init(name)
    self.name = name
    self.wire1 = MockBus()
    self.commands = {}
    self.now = 0
  end
  def i2c_enabled(id) return self.conflict == id end
  def arch() return self.name end
  def eth() return {"up":true,"ip":"192.0.2.215"} end
  def wifi() return {"up":false,"ip":"192.0.2.4"} end
  def millis(delay) return self.now + delay end
  def time_reached(t) return self.now >= t end
  def delay_microseconds(n)
    self.wire1.elapsed_us += n
    self.now += 1
  end
  def add_cmd(name,f) self.commands[name] = f end
  def add_driver(d) self.driver = d end
  def resp_cmnd_str(msg) self.reply = msg end
  def cmd(name,s)
    self.reply = nil
    self.commands[name](name,1,s,nil)
    assert(self.reply != nil)
  end
  def tick(ms)
    self.now += ms
    self.driver.every_100ms()
  end
end
var tasmota = nil
def start(arch)
  if global.contains("shop32_instance") global.undef("shop32_instance") end
  pins = {}
  ever_high = false
  funcs = arch == "esp32s3" ? {18:20,17:19} : {23:20,21:19}
  tasmota = MockTasmota(arch)
end
def refusal()
  var failed = false
  try
    compile("shop32.be","file")()
  except "shop32"
    failed = true
  end
  assert(failed && tasmota.driver == nil)
end

start("esp32")
refusal()
start("esp32s3")
funcs[15] = 1
refusal()
start("esp32s3")
funcs[17] = 20
refusal()
start("esp32s3")
tasmota.conflict = 14
refusal()
start("esp32s3")
tasmota.wire1.ready = false
refusal()
print("PASS board, pin, bus and conflict guards")

for arch : ["esp32s3","esp32p4"]
  start(arch)
  compile("shop32.be","file")()
  var repeated = false
  try
    compile("shop32.be","file")()
  except "shop32"
    repeated = true
  end
  assert(repeated)
  var b = tasmota.wire1
  var run = arch == "esp32s3" ? 16 : 22
  var key = arch == "esp32s3" ? 15 : 26
  assert(pins[run] == 0 && b.writes == 4)
  assert(!ever_high && !tasmota.driver.armed)
  tasmota.cmd("ShopStatus","")
  assert(tasmota.reply == "STOP Both banks awake OLED ASLEEP")
  for a : 64..65
    assert(b.reg[a][0] == 0x20 && b.reg[a][1] == 5 && b.wake_reads[a] == 1)
    assert(b.reg[a][254] == 0x1E)
    for r : 6..69 assert(b.reg[a][r] == 0) end
  end
  print("PASS",arch,"cold load, MODE2 before wake, wait, both modes read back, no RUN pulse or PWM writes")
  tasmota.cmd("ShopSet","1,4096")
  assert(pins[run] == 0 && b.writes == 4)
  tasmota.cmd("ShopArm","")
  assert(pins[run] == 0 && b.writes == 4)
  tasmota.cmd("ShopArm","ARM")
  assert(ever_high && pins[run] == 1 && b.writes == 44,tasmota.reply)
  for a : 64..65
    assert(b.reg[a][0] == 32 && b.reg[a][1] == 5 && b.reg[a][254] == 5)
    for n : 0..15 assert(b.read(a,6+4*n,4) == 16) end
  end
  for ch : 1..32
    var a = ch < 17 ? 64 : 65
    var reg = 6 + 4*((ch-1)%16)
    for duty : [0,1,255,256,1556,1597,1638,1720,1761,1792,1843,1966,2048,2253,3072,4095,4096]
      tasmota.cmd("ShopSet",str(ch)+","+str(duty))
      assert(pins[run] == 1,tasmota.reply)
      var on = b.reg[a][reg] + b.reg[a][reg+1]*256
      var off = b.reg[a][reg+2] + b.reg[a][reg+3]*256
      assert(on == (duty == 4096 ? 4096 : 0))
      assert(off == (duty == 0 ? 4096 : (duty == 4096 ? 0 : duty)))
    end
  end
  print("PASS",arch,"32 channels x 17 duties, MODE2, prescales, endpoint flags and arm")
  assert(size(b.screen) == 1 && b.screen[0][1][0] == 0xAE)
  pins[key] = 0
  tasmota.tick(100)
  assert(pins[run] == 1)
  assert(size(b.screen) == 74 && b.screen[-1][1][0] == 0xAF)
  var lit = 0
  for page : 0..7
    assert(b.screen[1+9*page][1][0] == 0xB0+page)
    for idx : 2+9*page..9+9*page
      assert(b.screen[idx][0] == 0x40 && size(b.screen[idx][1]) == 16)
      if page == 2 || page == 3
        for i : 0..15 if b.screen[idx][1][i] != 0 lit += 1 end end
      end
    end
  end
  assert(lit > 60)
  assert(tasmota.driver.ip(tasmota.eth()) == "192.0.2.215")
  assert(tasmota.driver.ip(tasmota.wifi()) == "-")
  tasmota.tick(14999)
  assert(size(b.screen) == 74)
  tasmota.tick(1)
  assert(size(b.screen) == 75 && b.screen[-1][1][0] == 0xAE)
  tasmota.tick(100)
  assert(size(b.screen) == 75)
  pins[key] = 1 tasmota.tick(100)
  pins[key] = 0 tasmota.tick(100)
  assert(size(b.screen) == 148 && b.screen[-1][1][0] == 0xAF)
  tasmota.cmd("ShopStatus","")
  assert(tasmota.reply == "RUN OLED ON")
  tasmota.tick(105000)
  assert(pins[run] == 0)
  tasmota.cmd("ShopStatus","")
  assert(tasmota.reply == "STOP 120 s idle OLED ASLEEP")
  print("PASS",arch,"OLED 8 pages, IPv4, offline Wi-Fi, 15 s sleep, re-press, bench timeout")
  for invalid : ["0,0","33,1","1,-1","1,4097","1,1.5","1,","+,2","3,00000","1,2,3","1,junk",""]
    tasmota.cmd("ShopArm","ARM")
    assert(pins[run] == 1)
    tasmota.cmd("ShopSet",invalid)
    assert(pins[run] == 0)
  end
  tasmota.cmd("ShopArm","ARM")
  tasmota.cmd("ShopStop","")
  assert(pins[run] == 0)
  b.missing = 65
  tasmota.cmd("ShopArm","ARM")
  assert(pins[run] == 0)
  b.missing = nil
  tasmota.cmd("ShopArm","ARM")
  b.corrupt = 6
  tasmota.cmd("ShopSet","17,1")
  assert(pins[run] == 0)
  b.corrupt = nil
  tasmota.cmd("ShopArm","ARM")
  b.nak = 64
  tasmota.cmd("ShopSet","1,1")
  assert(pins[run] == 0)
  b.nak = nil
  tasmota.cmd("ShopArm","ARM")
  b.reg[65][254] = 3
  tasmota.tick(300)
  assert(pins[run] == 0)
  tasmota.cmd("ShopArm","ARM")
  b.reg[64][1] = 4
  tasmota.tick(300)
  assert(pins[run] == 0)
  tasmota.driver.prescale = [5,4]
  tasmota.cmd("ShopArm","ARM")
  assert(pins[run] == 1 && b.reg[64][254] == 5 && b.reg[65][254] == 4)
  tasmota.cmd("ShopSet","1,1761")
  var before = b.read(64,6,4)
  pins[key] = 1 tasmota.tick(100)
  b.nak = 0x3C
  pins[key] = 0 tasmota.tick(100)
  assert(pins[run] == 1 && b.read(64,6,4) == before)
  tasmota.cmd("ShopStatus","")
  assert(tasmota.reply == "RUN OLED UNAVAILABLE")
  tasmota.cmd("ShopSet","17,2048")
  assert(pins[run] == 1)
  b.missing = 65
  tasmota.tick(300)
  assert(pins[run] == 0)
  print("PASS",arch,"STOP, malformed input, absent bank, corrupt read, NACK, mode and prescale changes")
  print("PASS",arch,"OLED NACK keeps RUN and level, later PWM fault drops RUN")
  start(arch)
  tasmota.wire1.missing = 64
  tasmota.wire1.nak = 65
  compile("shop32.be","file")()
  tasmota.cmd("ShopStatus","")
  assert(tasmota.reply == "STOP Check PCA modes 0x40 0x41 OLED ASLEEP")
  assert(!ever_high && pins[run] == 0)
  for bad : 64..65
    for fault : ["missing","mode2","nack","throw","mismatch"]
      start(arch)
      var bus = tasmota.wire1
      bus.broken = bad
      bus.fault = fault
      if fault == "missing" bus.missing = bad end
      compile("shop32.be","file")()
      var good = bad == 64 ? 65 : 64
      var address = bad == 64 ? "0x40" : "0x41"
      tasmota.cmd("ShopStatus","")
      assert(tasmota.reply == "STOP Check PCA modes " + address + " OLED ASLEEP",tasmota.reply)
      assert(!ever_high && pins[run] == 0 && !tasmota.driver.armed)
      assert(bus.reg[good][0] == 0x20 && bus.reg[good][1] == 5 && bus.wake_reads[good] == 1)
      tasmota.cmd("ShopArm","ARM")
      assert(!ever_high && pins[run] == 0 && !tasmota.driver.armed)
      bus.missing = nil
      bus.broken = nil
      tasmota.tick(1000)
      assert(!ever_high)
      tasmota.cmd("ShopArm","ARM")
      assert(pins[run] == 1)
    end
  end
  print("PASS",arch,"both banks failed, each absent, MODE2 NACK, wake NACK, exception and read mismatch, healthy peer, manual recovery")
  start(arch)
  tasmota.wire1.missing = 64
  compile("shop32.be","file")()
  assert(pins[run] == 0 && tasmota.wire1.reg[65][1] == 5)
  tasmota.cmd("ShopArm","ARM")
  assert(pins[run] == 0)
  tasmota.wire1.missing = nil
  tasmota.cmd("ShopArm","ARM")
  assert(pins[run] == 1)
  tasmota.wire1.nak = 0x3C
  tasmota.wire1.missing = 64
  pins[key] = 0 tasmota.tick(100)
  assert(pins[run] == 0)
  start(arch)
  tasmota.wire1.nak = 0x3C
  compile("shop32.be","file")()
  tasmota.cmd("ShopArm","ARM")
  assert(pins[run] == 1 && !tasmota.driver.oled)
  tasmota.now += 120000
  tasmota.cmd("ShopStatus","")
  assert(pins[run] == 0 && tasmota.reply == "STOP 120 s idle OLED UNAVAILABLE")
  print("PASS",arch,"startup bank or OLED failure, simultaneous fault, timeout before next tick")
end
start("esp32s3")
tasmota.wire1.missing = 0x3C
compile("shop32.be","file")()
tasmota.cmd("ShopArm","ARM")
pins[15] = 0 tasmota.tick(100)
assert(pins[16] == 1 && size(tasmota.wire1.screen) == 0)
tasmota.driver.save_before_restart()
assert(pins[16] == 0)
print("PASS no OLED, restart disarm")
print("PASS Shop32 host simulation")
