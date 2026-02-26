local swupdate = require ("lua_swupdate")
local progress = swupdate.progress () 

local progress_conn = assert (progress:connect (), "bad progress:connect()")

assert (4711 == progress_conn, "bad progress fd")

local test_data_chunk, err = loadfile ("test_data.lua", "t")
if not test_data_chunk
then
        error ("loading failed: " .. err)
end

local test_data_mod = test_data_chunk ()

local test_data = test_data_mod.gen (swupdate)

for i, k in ipairs (test_data)
do
        local recv_msg = assert (progress:receive (), "bad progress:receive()")
        assert (recv_msg.apiversion == test_data_mod.apiversion,
                        "bad apiversion")
        assert (recv_msg.download == k.download, "bad download")
        assert (recv_msg.source == k.source, "bad source")
        assert (recv_msg.nsteps == k.nsteps, "bad nsteps")
        assert (recv_msg.step == k.step, "bad step")
        assert (recv_msg.percent == k.percent, "bad percent")
        assert (recv_msg.artifact == k.artifact, "bad artifact")
        assert (recv_msg.handler == k.handler, "bad handler")
        assert (recv_msg.info == k.info, "bad info")
end

local ok = progress:receive ()
assert (not ok, "bad final progress:receive()")


local control = swupdate.control ()
local control_conn = assert (control:connect (), "bad control:connect()")

test_data_chunk, err = loadfile ("ipc_test_data.lua", "t")
if not test_data_chunk
then
        error ("loading failed: " .. err)
end

test_data_mod = test_data_chunk ()

test_data = test_data_mod.gen (swupdate)
for k, v in pairs (test_data) do print (k, v) end

for i = 1, test_data_mod.sent_msgs
do
        for k, v in pairs (test_data [i]) do print (k, v) end
        ok = control:write (test_data [i].msg)
        assert (ok, "bad control:write()")
end

ok = progress:close ()
assert (ok, "bad control:close ()")
