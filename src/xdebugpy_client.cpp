/***************************************************************************
* Copyright (c) 2018, Martin Renou, Johan Mabille, Sylvain Corlay, and     *
* Wolf Vollprecht                                                          *
* Copyright (c) 2018, QuantStack                                           *
*                                                                          *
* Distributed under the terms of the BSD 3-Clause License.                 *
*                                                                          *
* The full license is in the file LICENSE, distributed with this software. *
****************************************************************************/

#include "nlohmann/json.hpp"
#include "xeus/xmessage.hpp"
#include "xeus/xeus_context.hpp"
#include "xdebugpy_client.hpp"

#include <stdexcept>
#include <thread>
#include <chrono>

namespace nl = nlohmann;

namespace xpyt
{
#if XEUS_VERSION_MAJOR >= 6
    namespace
    {
        const xeus::xkernel_configuration& require_kernel_configuration(const xeus::xconfiguration& config)
        {
            const auto* kernel_config = std::get_if<xeus::xkernel_configuration>(&config);
            if (kernel_config == nullptr)
            {
                throw std::runtime_error("xdebugpy_client requires kernel configuration");
            }
            return *kernel_config;
        }
    }
#endif

    xdebugpy_client::xdebugpy_client(xeus::xcontext& context,
                                     const xeus::xconfiguration& config,
                                     int socket_linger,
                                     const xdap_tcp_configuration& dap_config,
                                     const event_callback& cb)
#if XEUS_VERSION_MAJOR >= 6
        : base_type(context, require_kernel_configuration(config), socket_linger, dap_config, cb)
#else
        : base_type(context, config, socket_linger, dap_config, cb)
#endif
    {
    }

    void xdebugpy_client::handle_event(nl::json message)
    {
        forward_event(std::move(message));
    }

    nl::json xdebugpy_client::get_stack_frames(int thread_id, int seq)
    {
        nl::json request = {
            {"type", "request"},
            {"seq", seq},
            {"command", "stackTrace"},
            {"arguments", {
                {"threadId", thread_id}
            }}
        };

        send_dap_request(std::move(request));

        nl::json reply = wait_for_message([](const nl::json& message)
        {
            return message["type"] == "response" && message["command"] == "stackTrace";
        });
        return reply["body"]["stackFrames"];
    }
}

