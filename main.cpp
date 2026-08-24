#include <cstdint>
#include <cstring>
#include <iostream>
#include <xcb/render.h>
#include <xcb/xcb.h>
#include <cstdlib>
#include <xcb/xproto.h>
#include <xcb/randr.h>

bool set_crtc_transform(xcb_connection_t* connection, xcb_randr_crtc_t crtc, double matrix[3][3]) {

    xcb_render_transform_t xcb_transform;

    // Row 1
    xcb_transform.matrix11 = static_cast<xcb_render_fixed_t>(matrix[0][0] * 65536.0);
    xcb_transform.matrix12 = static_cast<xcb_render_fixed_t>(matrix[0][1] * 65536.0);
    xcb_transform.matrix13 = static_cast<xcb_render_fixed_t>(matrix[0][2] * 65536.0);

    // Row 2
    xcb_transform.matrix21 = static_cast<xcb_render_fixed_t>(matrix[1][0] * 65536.0);
    xcb_transform.matrix22 = static_cast<xcb_render_fixed_t>(matrix[1][1] * 65536.0);
    xcb_transform.matrix23 = static_cast<xcb_render_fixed_t>(matrix[1][2] * 65536.0);

    // Row 3
    xcb_transform.matrix31 = static_cast<xcb_render_fixed_t>(matrix[2][0] * 65536.0);
    xcb_transform.matrix32 = static_cast<xcb_render_fixed_t>(matrix[2][1] * 65536.0);
    xcb_transform.matrix33 = static_cast<xcb_render_fixed_t>(matrix[2][2] * 65536.0);

    //scaling filter -> bilinear
    const char* filter_name = "bilinear";
    uint16_t filter_len = strlen(filter_name);

    xcb_void_cookie_t cookie = xcb_randr_set_crtc_transform_checked(connection, crtc, xcb_transform, filter_len, filter_name, 0, nullptr); //last 2nd is number of filter params
    xcb_generic_error_t* error = xcb_request_check(connection, cookie);

    if (error) {
        std::cerr << "Error Occured.. Err Code : " << (int)error->error_code << " while doing transformation..\n";
        free(error);
        return false;
    }

    xcb_flush(connection);
    return true;

}

int main() {

    xcb_connection_t* connection = xcb_connect(nullptr, nullptr);
    if (xcb_connection_has_error(connection)) {
       std::cerr << "Error when establishing XCB connection..\nExiting.\n";
       return EXIT_FAILURE;
    }

    //getting xrandr data to check if its available to do so
    const xcb_query_extension_reply_t* external_reply = xcb_get_extension_data(connection, &xcb_randr_id);
    if (!external_reply) {
        std::cerr << "XRandR not supported..\nExiting.\n";
        return EXIT_FAILURE;
    }

    //get current focus window
    xcb_get_input_focus_cookie_t focus_cookie = xcb_get_input_focus(connection);
    xcb_get_input_focus_reply_t* focus_reply = xcb_get_input_focus_reply(connection, focus_cookie, nullptr); //rn the err ptr is null(?)

    if (focus_reply) {
        xcb_window_t active_window = focus_reply->focus;
        std::cout << "Targetted Window ID is : " << std::hex << active_window << std::dec << std::endl;
        free(focus_reply);
    }

    //xrandr setup
    const xcb_setup_t* setup = xcb_get_setup(connection);
    xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup); //loop thru available screens
    xcb_screen_t* screen = iter.data; //primary screen

    //request xrandr resources
    xcb_randr_get_screen_resources_cookie_t randr_cookie = xcb_randr_get_screen_resources(connection, screen->root);
    xcb_randr_get_screen_resources_reply_t* randr_reply = xcb_randr_get_screen_resources_reply(connection, randr_cookie, nullptr);

    if (!randr_reply) {
        std::cerr << "Error when requesting XRandR..Exiting.\n";
        return EXIT_FAILURE;
    }

    //we can get the crtc stuff directly with xcb xrandr funcs?
    xcb_randr_crtc_t* crtcs = xcb_randr_get_screen_resources_crtcs(randr_reply);
    int num_crtcs = xcb_randr_get_screen_resources_crtcs_length(randr_reply);

    std::cout << "Found " << num_crtcs << "CRTCS.\n";

    for (int i = 0; i < num_crtcs; i++) {

        xcb_randr_crtc_t crtc = crtcs[i];

        //fill the crtc types
        xcb_randr_get_crtc_info_cookie_t info_cookie = xcb_randr_get_crtc_info(connection, crtc, randr_reply->config_timestamp);
        xcb_randr_get_crtc_info_reply_t* info_reply = xcb_randr_get_crtc_info_reply(connection, info_cookie, nullptr);

        if (!info_reply)
            continue;

        std::cout << "CRTC ID : " << crtc << "\n";

        //iterate till you find the crtc thats displaying
        if (info_reply->mode == XCB_NONE) {
            std::cout << "Status : Disabled..\n";
            free(info_reply);
            continue;
        }

        //standard crtc geom config : got this from llm cant be bothered to search and find for testing
        std::cout << "  Geometry: " << info_reply->x << "x" << info_reply->y << "\n";
        std::cout << "  Size:     " << info_reply->width << "x" << info_reply->height << "\n";
        std::cout << "  Rotation: " << (int)info_reply->rotation << "\n";
        std::cout << "  Mode ID:  " << info_reply->mode << "\n";
        std::cout << "  Outputs:  " << xcb_randr_get_crtc_info_outputs_length(info_reply) << "\n";

        //test matrix
        double zoom[3][3] = {
            {2.0, 0.0, -0.5},
            {0.0, 2.0, -0.5},
            {0.0, 0.0,  1.0}
        };

        double identity[3][3] = {
            {2.0, 0.0, -960.0},
            {0.0, 2.0, -540.0},
            {0.0, 0.0, 1.0}
        };

        double transform[3][3] = { // THIS IS THE WORKING MATRIX HOLY SHIT WHY DID I WASTE SM TIME GETING THE RIGHT ONE
            {0.5, 0.0, 0},
            {0.0, 0.5, 0.0},
            {0.0, 0.0, 1.0}
        };

        double xoom[3][3] = {
            {0.5, 0.0, 480.0},
            {0.0, 0.5, 270.0},
            {0.0, 0.0, 1.0}
        };

        if (!set_crtc_transform(connection, crtc, transform)) {
            std::cerr << "Transform failed on CRTC " << crtc << "\n";
        } else {
            std::cout << "Transform applied to CRTC " << crtc << "\n";

            //now actually commit the applied transform
            xcb_randr_set_crtc_config_cookie_t config_cookie = xcb_randr_set_crtc_config(connection, crtc, randr_reply->config_timestamp, info_reply->timestamp, info_reply->x, info_reply->y, info_reply->mode, info_reply->rotation, xcb_randr_get_crtc_info_outputs_length(info_reply), xcb_randr_get_crtc_info_outputs(info_reply));
            xcb_generic_error_t* error = nullptr;

            xcb_randr_set_crtc_config_reply_t* reply = xcb_randr_set_crtc_config_reply(connection, config_cookie, &error);

            if (error) {
                std::cerr << "CRTC config failed: " << static_cast<int>(error->error_code)<< "\n";
                free(error);
            }
        }


    }


    xcb_disconnect(connection);

    return 0;
}
