local function setup_data (
                status,
                download,
                source,
                nsteps,
                step,
                percent,
                artifact,
                handler,
                info)

        if "" == info
        then info = nil
        end

        return {
                download = download,
                source = source,
                nsteps = nsteps,
                step = step,
                percent = percent,
                artifact = artifact,
                handler = handler,
                info = info,
        }
end

function gen_test_data (swupdate)

        return {

# define        PROGRESS_MSG_INIT(\
                        STATUS,\
                        DWL_PERCENT,\
                        DWL_BYTES,\
                        NSTEPS,\
                        CUR_STEP,\
                        CUR_PERCENT,\
                        CUR_IMAGE,\
                        HND_NAME,\
                        SOURCE,\
                        INFO\
                        )\
                setup_data (\
                        swupdate.RECOVERY_STATUS.STATUS,\
                        DWL_PERCENT,\
                        swupdate.sourcetype.SOURCE_ ## SOURCE,\
                        NSTEPS,\
                        CUR_STEP,\
                        CUR_PERCENT,\
                        CUR_IMAGE,\
                        HND_NAME,\
                        INFO\
                ),

# include       "test_data.h"
        }
end

return {
        gen = gen_test_data,
        apiversion = API_VERSION,
}
