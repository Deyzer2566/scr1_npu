src_dir := $(dir $(lastword $(MAKEFILE_LIST)))

c_src := sc_print.c neural.c prog.c mnist_test_data.c

include $(inc_dir)/common.mk

default: log_requested_tgt $(bld_dir)/neural.elf $(bld_dir)/neural.hex $(bld_dir)/neural.dump

log_requested_tgt:
	echo neural.hex>> $(bld_dir)/test_info

clean:
	$(RM) $(c_objs) $(asm_objs) $(bld_dir)/neural.elf $(bld_dir)/neural.hex $(bld_dir)/neural.dump