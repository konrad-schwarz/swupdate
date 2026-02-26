# Copyright (C) 2014-2018 Stefano Babic <stefano.babic@swupdate.org>
#
# SPDX-License-Identifier:     GPL-2.0-only
obj-$(CONFIG_LUA)	+= mock_lua_swupdate.o

EXTRA_CFLAGS += -fPIC

.PHONY: test
test: test_data.lua ipc_test_data.lua
	 LD_PRELOAD=../mock_lua_swupdate.so\
	 LUA_CPATH=$$(cd .. && pwd)/?.so.0.1';;'\
	 gdb --args lua test.lua

test_data.lua: test_data.lua.h test_data.h
	cpp -P -o $@ test_data.lua.h 

ipc_test_data.lua: ipc_test_data.lua.h ipc_test_data.h
	cpp -P -o $@ ipc_test_data.lua.h 
