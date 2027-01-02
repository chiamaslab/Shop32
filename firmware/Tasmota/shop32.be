# Shop32 Rev F | Tasmota Berry bench extension
# Only for the specified narrow J11 modules with the Rev F pin map.
# Prototype. No automatic arm on boot. A hardware override can release
# all DIM pairs independently. RUN low does not isolate fixture power.
import gpio
import global
import string

class Shop32
  var io, run_pin, key_pin, armed, until_idle, check_at
  var oled, awake, pressed, sleep_at, prescale, stop_reason

  def init()
    if global.contains("shop32_instance")
      raise "shop32", "Already loaded. Restart before loading new code"
    end
    var cfg = {"esp32s3":[18,17,16,15], "esp32p4":[23,21,22,26]}.find(tasmota.arch())
    if cfg == nil raise "shop32", "Wrong architecture" end
    self.run_pin = cfg[2]
    self.key_pin = cfg[3]
    if gpio.get_pin_type(self.run_pin) != 0 || gpio.get_pin_type(self.key_pin) != 0
      raise "shop32", "Set RUN and display key to None in the template"
    end
    gpio.pin_mode(self.run_pin, gpio.OUTPUT)
    self.stop("Boot")
    gpio.pin_mode(self.key_pin, gpio.INPUT_PULLUP)
    self.pressed = gpio.digital_read(self.key_pin) == 0
    self.io = tasmota.wire1
    if !self.io.enabled() || gpio.get_pin_type(cfg[0]) != 20 || gpio.get_pin_type(cfg[1]) != 19 ||
       gpio.get_pin_type_index(cfg[0]) != 0 || gpio.get_pin_type_index(cfg[1]) != 0
      raise "shop32", "Check SDA/SCL assignments for I2C bus 1"
    end
    # Reserve 0x3C, 0x40, 0x41 and power-on ALLCALL 0x70 for this bus.
    # Check the enable bits even if the stock sensor is compiled out.
    for id : [1,2,5,9,14,15,35,45,47,55,63,64,72,88]
      if tasmota.i2c_enabled(id)
        raise "shop32", "Disable conflicting I2CDriver" + str(id) + " first"
      end
    end
    # 25 MHz nominal -> 1017 Hz. Measure A and B. Use 4 on a slow bank and retest.
    self.prescale = [5,5]
    try
      self.disabled_high(true)
      self.stop_reason = "Both banks awake"
    except .. as e,m
      self.stop(str(m))
    end
    self.awake = false
    try
      self.oled = self.io.detect(0x3C)
      if self.oled
        # Typical 128x64 SSD1306 module with internal charge pump, page mode.
        self.send(0, bytes("AED580A83FD300408D142002A1C8DA12817FD9F1DB40A4A62E"))
      end
    except .. as e,m
      self.display_failed(m)
    end
    tasmota.add_cmd("ShopArm", / c,i,p,j -> self.command(c,p))
    tasmota.add_cmd("ShopSet", / c,i,p,j -> self.command(c,p))
    tasmota.add_cmd("ShopStop", / c,i,p,j -> self.command(c,p))
    tasmota.add_cmd("ShopStatus", / c,i,p,j -> self.command(c,p))
    tasmota.add_driver(self)
    global.shop32_instance = self
    print("Shop32 F: STOP",self.stop_reason,"OLED",self.oled)
  end

  def stop(reason)
    gpio.digital_write(self.run_pin, 0)
    self.armed = false
    self.stop_reason = reason
  end

  def save_before_restart()
    self.stop("Restart")
    try
      if self.awake self.send(0, bytes("AE")) end
    except .. as e,m
      self.display_failed(m)
    end
  end

  # RUN low. MODE2 OUTDRV=1 and OUTNE=01 drive HIGH with OE high.
  # POR defaults are asleep with outputs LOW. On load wake each bank
  # without arming. On arm, the prescale sequence below handles wake-up.
  def disabled_high(wake)
    var failed = ""
    for a : 0x40..0x41
      var ok = false
      try
        ok = self.io.write(a,1,0x05,1) && self.io.read(a,1,1) == 0x05
        if ok && wake
          ok = self.io.write(a,0,0x20,1)  # AI on, SLEEP off, ALLCALL off
          if ok
            tasmota.delay_microseconds(1000)  # NXP specifies up to 500 us
            ok = self.io.read(a,0,2) == 0x2005
          end
        end
      except ..
        ok = false
      end
      # A faulty bank must not prevent the other bank's wake attempt.
      if !ok failed += (a == 0x40 ? " 0x40" : " 0x41") end
    end
    if failed != "" raise "shop32", "Check PCA modes" + failed end
  end

  def verify()
    for a : 0x40..0x41
      if self.io.read(a,0,2) != 0x2005 || self.io.read(a,0xFE,1) != self.prescale[a-0x40]
        raise "shop32", "PWM mode, prescale or bus fault"
      end
    end
  end

  def level(ch,raw)
    var a = ch <= 16 ? 0x40 : 0x41
    var reg = 6 + 4 * ((ch - 1) % 16)
    # Tasmota Wire.write serializes the integer MSB first.
    # Registers are ON_L, ON_H, OFF_L, OFF_H. Use the true endpoint bits.
    var word = ((raw & 255) << 8) | (raw >> 8)
    if raw == 0 word = 0x00000010 end
    if raw == 4096 word = 0x00100000 end
    if !self.io.write(a,reg,word,4) || self.io.read(a,reg,4) != word
      raise "shop32", "PWM transfer or readback failed on CH" + str(ch)
    end
  end

  def arm()
    self.stop("Arming")
    self.disabled_high(false)
    for a : 0x40..0x41
      if !self.io.write(a,0,0x30,1) || !self.io.write(a,0xFE,self.prescale[a-0x40],1) ||
         !self.io.write(a,0,0x20,1)
        raise "shop32", "Cannot initialize both banks"
      end
      tasmota.delay_microseconds(1000)
    end
    # Overwrite remembered PWM data. STOP on PWM write clears RESTART.
    for ch : 1..32 self.level(ch,0) end
    self.verify()
    self.check_at = tasmota.millis(300)
    self.until_idle = tasmota.millis(120000)
    gpio.digital_write(self.run_pin, 1)
    self.armed = true
  end

  def decimal(s)
    if size(s) < 1 || size(s) > 4 raise "shop32", "Expected decimal digits" end
    for i : 0..size(s)-1
      if string.find("0123456789",s[i]) < 0 raise "shop32", "Expected decimal digits" end
    end
    return int(s)
  end

  def command(c,p)
    try
      if self.armed && tasmota.time_reached(self.until_idle)
        self.stop("120 s idle")
        if c == "ShopSet" raise "shop32", "120 s idle. Use ShopArm ARM" end
      end
      if c == "ShopArm"
        if p != "ARM" raise "shop32", "Use ShopArm ARM" end
        self.arm()
      elif c == "ShopSet"
        if !self.armed
          raise "shop32", "Use ShopArm ARM first"
        end
        var parts = string.split(p,",")
        if size(parts) != 2 raise "shop32", "Use ShopSet CH,RAW" end
        var ch = self.decimal(parts[0])
        var raw = self.decimal(parts[1])
        if ch < 1 || ch > 32 || raw > 4096 raise "shop32", "CH 1-32 RAW 0-4096" end
        self.verify()
        self.level(ch,raw)
        self.until_idle = tasmota.millis(120000)
      elif c == "ShopStop"
        self.stop("Manual")
      end
      var state = self.armed ? "RUN" : "STOP " + self.stop_reason
      var screen = self.oled ? (self.awake ? "ON" : "ASLEEP") : "UNAVAILABLE"
      tasmota.resp_cmnd_str(state + " OLED " + screen)
    except .. as e,m
      self.stop(str(m))
      tasmota.resp_cmnd_str("STOP " + str(m))
    end
  end

  def display_failed(message)
    self.oled = false
    self.awake = false
    print("Shop32 F: OLED unavailable",message)
  end

  # An ACK on the optional display is checked independently of the PWM banks.
  def send(prefix,data)
    self.io._begin_transmission(0x3C)
    self.io._write(prefix)
    self.io._write(data)
    if self.io._end_transmission() != 0
      raise "shop32", "OLED write failed"
    end
  end

  # Three columns of five pixels per glyph, doubled and centered in an 8x16 cell.
  def line(row,s)
    var glyph = {
      "0":[31,17,31], "1":[18,31,16], "2":[29,21,23], "3":[21,21,31],
      "4":[7,4,31], "5":[23,21,29], "6":[31,21,29], "7":[1,1,31],
      "8":[31,21,31], "9":[23,21,31], ".":[0,16,0], " ":[0,0,0],
      "E":[31,21,17], "T":[1,31,1], "H":[31,4,31], "I":[17,31,17],
      "P":[31,5,7], "F":[31,5,1], "W":[31,8,31], "-":[4,4,4]
    }
    var lo = bytes(128).resize(128)
    var hi = bytes(128).resize(128)
    var x = 65 - 4 * size(s)
    for i : 0..size(s)-1
      for col : glyph[s[i]]
        var v = 0
        for bit : 0..4
          if (col & (1 << bit)) != 0 v |= 3 << (3 + bit*2) end
        end
        lo[x] = v & 255  lo[x+1] = lo[x]
        hi[x] = v >> 8   hi[x+1] = hi[x]
        x += 2
      end
      x += 2
    end
    var page = row*2
    for data : [lo,hi]
      var cmd = bytes("B00010")
      cmd[0] = 0xB0 + page
      self.send(0,cmd)
      for i : 0..7 self.send(0x40,data[16*i..16*i+15]) end
      page += 1
    end
  end

  def ip(net)
    var addr = net.find("ip")
    if !net.find("up") || !addr || addr == "0.0.0.0" || size(addr)>15 return "-" end
    return addr
  end

  def display_tick()
    if !self.oled return end
    var down = gpio.digital_read(self.key_pin) == 0
    if down && !self.pressed
      self.line(0,"ETH IP")
      self.line(1,self.ip(tasmota.eth()))
      self.line(2,"WIFI IP")
      self.line(3,self.ip(tasmota.wifi()))
      self.send(0,bytes("AF"))
      self.awake = true
      self.sleep_at = tasmota.millis(15000)
    elif self.awake && tasmota.time_reached(self.sleep_at)
      self.send(0,bytes("AE"))
      self.awake = false
    end
    self.pressed = down
  end

  def every_100ms()
    try
      if self.armed
        if tasmota.time_reached(self.until_idle)
          self.stop("120 s idle")
          print("Shop32 F: STOP, 120 s idle")
        elif tasmota.time_reached(self.check_at)
          self.verify()
          self.check_at = tasmota.millis(300)
        end
      end
    except .. as e,m
      self.stop(str(m))
      print("Shop32 F: STOP",e,m)
    end
    try
      self.display_tick()
    except .. as e,m
      self.display_failed(m)
      # An OLED-only fault is nonfatal. A shared bus fault still drops RUN.
      if self.armed
        try
          self.verify()
        except .. as err,msg
          self.stop(str(msg))
          print("Shop32 F: STOP",err,msg)
        end
      end
    end
  end
end

Shop32()
