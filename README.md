# GBA Multiboot Enhanced
## This program is meant to send and execute a *multiboot-compatible* ROM on real Gameboy Advance (SP) hardware via the Link cable from a RaspberryPi, requiring no cartridge and only basic wiring in terms of hardware

![ignore my shitty hardware, trust](images/proof.jpg)
###### ignore my shitty hardware, trust

### But first, what is multiboot?
Upon booting its BIOS without any cartridge plugged in, the GBA (and **only** the GBA) goes in a state where it waits for some bytes to be received over the Link port to then reveive an executable ROM from that same port (you can also trigger that effect with a cart by holding start+select at boot), this was used for some games (like some mario games) to enable 2-console multiplayer with only one game cartridge.

In the technical side, that protocol loads ROM data starting at address `0x02000000` (so that is in WRAM, instead of the usual `0x08000000` that gets mapped to cartridge ROM) and the ROM is sent to the console through the SPI bus (which the Link port uses)

### Wait... how do i plug a GameBoy advance into a computer?
The RaspberryPi 2/3/4/5 board provides 40 GPIO pins including SPI interfaces on pins 19, 21 and 23, that's what we're gonna use. You can sacrifice an old/aftermarket Link cable and solder directly to the pins, or like i did reuse the Link connector from an old broken Gameboy and make a little adapter out of it

Here's a little wiring diagram so you know how to wire the thing:

![wiring diagram](images/wiring_info.png)
###### images from [RPi hardware docs](https://www.raspberrypi.com/documentation/computers/raspberry-pi.html) and [gba-remote-play](https://github.com/afska/gba-remote-play), slightly edited

### Usage:
//todo, or should i say "towrite"


#### TODO:
[ ] make this readme more clean and serious (and complete it)
[ ] Add new features to the code (save dumping, loading of classic GB games, a cleaner interface, etc...)

### Credits:
Ken Kaarvik: originally wrote the code back in Nov 13, 2010
akkera102: rewrote the code in 2014 and made the RPi version in May 20, 2016
