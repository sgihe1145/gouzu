#include "session.h"
#include "test.h"
#include <gtk/gtk.h>
#include <set>
using namespace coop;

namespace {
struct Window{
    Session game;
    GtkWidget *window,*stack,*screen,*own,*other,*info,*connect,*copy;
    int64_t entered=0;
    unsigned pressed=0,mouse=0;
    std::set<guint> down;
    bool invited=false,playing=false;
    explicit Window(Link& l,bool host):game(l,host){
        localHost=host;
        window=gtk_window_new(GTK_WINDOW_TOPLEVEL);
        gtk_window_set_title(GTK_WINDOW(window),host?"狗族 · 炼钢厂   /   1P 曲以达":"狗族 · 炼钢厂   /   2P 李鹏宇");
        gtk_window_set_default_size(GTK_WINDOW(window),960,540);
        g_signal_connect(window,"destroy",G_CALLBACK(gtk_main_quit),nullptr);
        stack=gtk_stack_new();gtk_container_add(GTK_CONTAINER(window),stack);
        auto panel=gtk_box_new(GTK_ORIENTATION_VERTICAL,15);
        gtk_container_set_border_width(GTK_CONTAINER(panel),32);
        gtk_widget_set_valign(panel,GTK_ALIGN_CENTER);
        gtk_stack_add_named(GTK_STACK(stack),panel,"lobby");
        auto row=[&](GtkWidget* w){gtk_box_pack_start(GTK_BOX(panel),w,FALSE,FALSE,0);};
        auto text=[&](const char* s){
            auto w=gtk_label_new(s);gtk_label_set_xalign(GTK_LABEL(w),0);row(w);return w;
        };
        auto head=text(host?"炼钢厂   /   1P  曲以达   ·   房主":"炼钢厂   /   2P  李鹏宇   ·   队友");
        gtk_widget_set_name(head,"heading");
        text("01    复制自己的连接码，私发给队友。连接码包含网络地址，请勿公开分享。");
        auto field=[&](GtkWidget*& entry,const char* label){
            auto line=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12);row(line);
            entry=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(entry),6000);
            gtk_box_pack_start(GTK_BOX(line),entry,TRUE,TRUE,0);
            auto btn=gtk_button_new_with_label(label);gtk_box_pack_end(GTK_BOX(line),btn,FALSE,FALSE,0);
            gtk_widget_set_sensitive(btn,false);return btn;
        };
        copy=field(own,"复制本机码");gtk_editable_set_editable(GTK_EDITABLE(own),FALSE);
        text("02    粘贴对方的连接码，双方都点「直连」。只接受可信好友私发的连接码。");
        connect=field(other,"开始直连");
        info=text("正在收集可用的网络地址…");gtk_widget_set_name(info,"info");
        text("试战仅开放厂区外围两波敌人。退出不会影响剧情存档。");
        screen=gtk_drawing_area_new();
        gtk_stack_add_named(GTK_STACK(stack),screen,"game");
        gtk_widget_add_events(screen,GDK_BUTTON_PRESS_MASK|GDK_BUTTON_RELEASE_MASK);
        auto css=gtk_css_provider_new();
        gtk_css_provider_load_from_data(css,
            "window {background:#0b1626;} label {color:#d8e4ef;font-size:16px;}"
            "#heading {color:#ffcd79;font-size:26px;font-weight:bold;}"
            "#info {color:#76dcca;} entry {background:#132940;color:#cce6ff;border:1px solid #42607b;padding:8px;}"
            "button {color:#0b1626;background:#86dfd2;padding:8px 18px;font-weight:bold;} button:disabled {background:#58778b;}",-1,nullptr);
        gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(css),800);
        g_object_unref(css);
        g_signal_connect(copy,"clicked",G_CALLBACK(+[](GtkButton*,Window* w){
            auto cb=gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
            gtk_clipboard_set_text(cb,gtk_entry_get_text(GTK_ENTRY(w->own)),-1);
            w->status("已复制，发给队友后等待对方的连接码。");
        }),this);
        g_signal_connect(connect,"clicked",G_CALLBACK(+[](GtkButton*,Window* w){
            std::string invite=gtk_entry_get_text(GTK_ENTRY(w->other));
            if(!w->game.link.accept(invite)){
                w->status("连接码无效，请确认一人创建、一人加入，并完整复制。");return;
            }
            w->entered=nowMs();w->status("等待对方完成配对…");
            gtk_widget_set_sensitive(w->connect,FALSE);gtk_widget_set_sensitive(w->other,FALSE);
        }),this);
        g_signal_connect(screen,"draw",G_CALLBACK(+[](GtkWidget* area,cairo_t* c,Window*)->gboolean{
            int width=gtk_widget_get_allocated_width(area);
            int height=gtk_widget_get_allocated_height(area);
            double scale=std::min(width/1280.,height/720.);
            cairo_set_source_rgb(c,.02,.04,.07);cairo_paint(c);
            cairo_translate(c,(width-scale*1280)/2,(height-scale*720)/2);
            cairo_scale(c,scale,scale);
            cairo_rectangle(c,0,0,1280,720);cairo_clip(c);
            render_design(c,g.time);return TRUE;
        }),this);
        for(const char* signal:{"key-press-event","key-release-event"})
            g_signal_connect(window,signal,G_CALLBACK(+[](GtkWidget*,GdkEventKey* e,Window* w)->gboolean{
                if(e->keyval==GDK_KEY_Escape){gtk_main_quit();return TRUE;}
                if(!w->playing)return FALSE;
                unsigned k=gdk_keyval_to_lower(e->keyval);
                if(e->type==GDK_KEY_RELEASE)w->down.erase(k);
                else if(w->down.insert(k).second)w->pressed|=key(k);
                return TRUE;
            }),this);
        for(const char* signal:{"button-press-event","button-release-event"})
            g_signal_connect(screen,signal,G_CALLBACK(+[](GtkWidget*,GdkEventButton* e,Window* w)->gboolean{
                unsigned mask=e->button==1?Attack:e->button==2?Skill:e->button==3?Dodge:0u;
                if(e->type==GDK_BUTTON_RELEASE)w->mouse&=~mask;
                else if(e->type==GDK_BUTTON_PRESS){w->mouse|=mask;w->pressed|=mask;}
                return TRUE;
            }),this);
        g_signal_connect(window,"focus-out-event",G_CALLBACK(+[](GtkWidget*,GdkEvent*,Window* w)->gboolean{
            w->down.clear();w->mouse=w->pressed=0;return FALSE;
        }),this);
        gtk_widget_show_all(window);
        g_timeout_add(8,+[](gpointer data)->gboolean{
            auto w=static_cast<Window*>(data);
            try{w->poll();}catch(const std::exception& e){
                std::cerr<<e.what()<<std::endl;gtk_main_quit();return FALSE;
            }
            return TRUE;
        },this);
    }
    void status(const char* message){gtk_label_set_text(GTK_LABEL(info),message);}
    static unsigned key(unsigned k){
        switch(k){
            case 'w':case GDK_KEY_Up:return Up;
            case 's':case GDK_KEY_Down:return Down;
            case 'a':case GDK_KEY_Left:return Left;
            case 'd':case GDK_KEY_Right:return Right;
            case 'j':return Attack;
            case ' ':return Dodge;
            case 'u':return Skill;
            default:return 0;
        }
    }
    void poll(){
        if(!invited){
            bool mapped=false;
            auto code=game.link.invitation(mapped);
            if(code.empty())return;
            gtk_entry_set_text(GTK_ENTRY(own),code.c_str());
            gtk_widget_set_sensitive(copy,TRUE);gtk_widget_set_sensitive(connect,TRUE);
            status(mapped?"已获得公网映射，可以尝试跨网直连。":"仅获得本机地址，建议在同一个局域网内试战。");
            invited=true;
        }
        if(!entered)return;
        unsigned held=mouse;
        for(auto k:down)held|=key(k);
        game.poll(nowMs(),held,pressed);pressed=0;
        if(!playing){
            if(game.active){
                gtk_stack_set_visible_child_name(GTK_STACK(stack),"game");playing=true;
            }else if(game.link.failed()||nowMs()-entered>30000){
                status("暂未直连成功。检查双方网络和防火墙，或重新启动生成新码。");
            }
        }
        waiting=!game.active;finished=game.outcome;
        if(playing)gtk_widget_queue_draw(screen);
    }
};
}
int main(int argc,char** argv){
    try{
        setenv("GOUZU_SAVE","/dev/null",1);
        juice_set_log_level(JUICE_LOG_LEVEL_ERROR);
        std::string flag=argc==2?argv[1]:"";
        if(flag=="--checks"){checks();return 0;}
        if(flag!="--host"&&flag!="--join"&&flag!="--test-host"&&flag!="--test-guest"){
            std::cerr<<"Usage: lab --host | --join\n";return 2;
        }
        bool host=flag=="--host"||flag=="--test-host";
        auto port=std::getenv("GOUZU_STUN_PORT");
        int number=port?std::stoi(port):3478;
        require(number>=1&&number<=65535,"bad STUN port");
        Link link(host,std::getenv("GOUZU_STUN"),uint16_t(number));
        localHost=host;
        if(flag=="--test-host"||flag=="--test-guest")autoPair(link,host);
        else{
            gtk_init(nullptr,nullptr);
            start();register_fonts();build_all_bg();
            Window window(link,host);gtk_main();
        }
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}
}
