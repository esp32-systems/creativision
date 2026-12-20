include ../../environment/system.make
APPNAME = crvision
#
#		The ROMs, from creativision-plus/roms. CART is the cartridge, e.g. make run CART="hapmon.rom"
#
ROMS = $(realpath $(ROOTDIR)../roms)
CART = police jump.rom
RUNARGS = -bios "$(ROMS)/creativision bios.rom" -cart "$(ROMS)/$(CART)"
include $(BUILDENVDIR)board.make
