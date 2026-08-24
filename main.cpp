#include <iostream>
#include <xcb/xcb.h>
#include <cstdlib>
#include <xcb/xproto.h>
#include <xcb/randr.h>

int main() {

    xcb_connection_t* connection = xcb_connect(nullptr, nullptr);
    if (xcb_connection_has_error(connection)) {
       std::cerr << "Error when establishing XCB connection..\nExiting.\n";
       return EXIT_FAILURE;
    }

    //getting current screen - idk if this is even needed XD
    /*const xcb_setup_t* setup = xcb_get_setup(connection);
    xcb_screen_iterator_t iter = xcb_setup_roots_iterator(setup);
    xcb_screen_t* screen = iter.data;*/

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

    int num_outputs = xcb_randr_get_screen_resources_outputs_length(randr_reply);
    xcb_randr_output_t* outputs = xcb_randr_get_screen_resources_outputs(randr_reply);

    for (int i = 0; i < num_outputs; i++) {

        xcb_randr_get_output_info_cookie_t out_cookie = xcb_randr_get_output_info(connection, outputs[i], randr_reply->config_timestamp); //last arg is liek get time of last successfull change
        xcb_randr_get_output_info_reply_t *out_reply = xcb_randr_get_output_info_reply(connection, out_cookie, nullptr);

        if (!out_reply)
            continue;

        //skip dc'd outputs
        if (out_reply->connection != XCB_RANDR_CONNECTION_CONNECTED) {
            free(out_reply);
            continue;
        }

        //do stuff if it has associated crtc
        xcb_randr_crtc_t crtc = out_reply->crtc;



        if (crtc != XCB_NONE) {

            char* name = (char*)xcb_randr_get_output_info_name(out_reply);
            int name_len = xcb_randr_get_output_info_name_length(out_reply);
            printf("Active Output: %.*s | CRTC ID: %d\n", name_len, name, crtc);

        }

    }

    //we can get the crtc stuff directly with xcb xrandr funcs?
    xcb_randr_crtc_t* crtcs = xcb_randr_get_screen_resources_crtcs(randr_reply);
    int num_crtcs = xcb_randr_get_screen_resources_crtcs_length(randr_reply);

    std::cout << "Found " << num_crtcs << "CRTCS.\n";

    for (int i = 0; i < num_crtcs; i++) {

        xcb_randr_crtc_t crtc = crtcs[i];

        //fill the crtc types
        xcb_randr_get_crtc_info_cookie_t info_cookie = xcb_randr_get_crtc_info(connection, crtc, XCB_CURRENT_TIME);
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


    }


    xcb_disconnect(connection);

    return 0;
}
