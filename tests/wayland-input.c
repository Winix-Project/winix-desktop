/* SPDX-License-Identifier: GPL-2.0-or-later
 * Test-only native input through KWin's fake-input protocol. Never installed.
 */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
#include "fake-input-client.h"
static struct org_kde_kwin_fake_input *input;
static void global(void *data,struct wl_registry *registry,uint32_t name,const char *interface,uint32_t version) {
    if(strcmp(interface,"org_kde_kwin_fake_input")==0)
        input=wl_registry_bind(registry,name,&org_kde_kwin_fake_input_interface,version<4?version:4);
}
static void removed(void *data,struct wl_registry *registry,uint32_t name) {}
static int inject(struct wl_display *display,const char *token) {
    double x,y;unsigned code,delay;
    if(sscanf(token,"move:%lf:%lf",&x,&y)==2)
        org_kde_kwin_fake_input_pointer_motion_absolute(input,wl_fixed_from_double(x),wl_fixed_from_double(y));
    else if(sscanf(token,"down:%u",&code)==1)org_kde_kwin_fake_input_button(input,code,1);
    else if(sscanf(token,"up:%u",&code)==1)org_kde_kwin_fake_input_button(input,code,0);
    else if(sscanf(token,"kd:%u",&code)==1)org_kde_kwin_fake_input_keyboard_key(input,code,1);
    else if(sscanf(token,"ku:%u",&code)==1)org_kde_kwin_fake_input_keyboard_key(input,code,0);
    else if(sscanf(token,"wait:%u",&delay)==1)usleep(delay*1000);
    else return 5;
    wl_display_roundtrip(display);usleep(50000);return 0;
}
int main(int argc,char **argv) {
    const int key=argc==3 && strcmp(argv[1],"key")==0;
    const int sequence=argc>=3 && strcmp(argv[1],"sequence")==0;
    const int hold=argc==2 && strcmp(argv[1],"hold")==0;
    const int pipe=argc==2 && strcmp(argv[1],"pipe")==0;
    if(argc!=4 && !key && !sequence && !hold && !pipe)return 2;
    struct wl_display *display=wl_display_connect(NULL);
    if(!display){fputs("Could not connect to the private Wayland display.\n",stderr);return 3;}
    struct wl_registry *registry=wl_display_get_registry(display);
    const struct wl_registry_listener listener={global,removed};
    wl_registry_add_listener(registry,&listener,NULL);
    wl_display_roundtrip(display);
    if(!input){fputs("The private KWin did not expose org_kde_kwin_fake_input; check the QA application's KDE service cache and interface permissions.\n",stderr);return 4;}
    org_kde_kwin_fake_input_authenticate(input,"Winix Desktop QA","Verify native desktop context menu");
    wl_display_roundtrip(display);
    /* Plasma must bind the newly advertised seat device before input arrives. */
    usleep(250000);
    if(hold) {while(wl_display_dispatch(display)>=0) {} return 0;}
    if(pipe) {
        char line[4096];
        while(fgets(line,sizeof(line),stdin)) {
            for(char *token=strtok(line," \n");token;token=strtok(NULL," \n"))if(inject(display,token))return 5;
            puts("OK");fflush(stdout);
        }
        wl_display_disconnect(display);return 0;
    }
    if(sequence) {
        for(int i=2;i<argc;++i) {
            if(inject(display,argv[i]))return 5;
        }
        usleep(200000);wl_display_disconnect(display);return 0;
    }
    if(key) {
        unsigned code=atoi(argv[2]);
        org_kde_kwin_fake_input_keyboard_key(input,code,1);
        org_kde_kwin_fake_input_keyboard_key(input,code,0);
        wl_display_roundtrip(display);
        usleep(200000);
        wl_display_disconnect(display);
        return 0;
    }
    org_kde_kwin_fake_input_pointer_motion_absolute(input,wl_fixed_from_double(atof(argv[1])),wl_fixed_from_double(atof(argv[2])));
    wl_display_roundtrip(display);
    usleep(100000);
    unsigned button=atoi(argv[3]);
    org_kde_kwin_fake_input_button(input,button,1);
    wl_display_roundtrip(display);
    usleep(50000);
    org_kde_kwin_fake_input_button(input,button,0);
    wl_display_roundtrip(display);
    usleep(200000);
    wl_display_disconnect(display);
    return 0;
}
