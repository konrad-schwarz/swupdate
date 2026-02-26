local function setup_data (msg)

        return {
                msg = msg,
        }
end

local function gen_ipc_test_data (swupdate)

        return {

# define        IPC_MSG_INIT(MSG)\
                setup_data (MSG),

# include       "ipc_test_data.h"
        }
end

return {
        gen = gen_ipc_test_data,
	sent_msgs = IPC_SENT_MSG,
}
