local swupdate = require ("lua_swupdate")
progress = swupdate.progress () 

progress_conn = assert (progress:connect ())

assert (4711 == progress_conn)

local test_data_chunk, err = loadfile ("test_data.lua", "t")
if not test_data_chunk
then
        error ("loading failed: " .. err)
end

test_data_mod = test_data_chunk ()

test_data = test_data_mod.gen (swupdate)

for i, k in ipairs (test_data)
do
        local recv_msg = assert (progress:receive ())
        assert (recv_msg.apiversion == test_data_mod.apiversion)
        assert (recv_msg.download == k.download)
        assert (recv_msg.source == k.source)
        assert (recv_msg.nsteps == k.nsteps)
        assert (recv_msg.step == k.step)
        assert (recv_msg.percent == k.percent)
        assert (recv_msg.artifact == k.artifact)
        assert (recv_msg.handler == k.handler)
        assert (recv_msg.info == k.info)
end

ok = progress:receive ()
print (ok)
assert (not ok)
