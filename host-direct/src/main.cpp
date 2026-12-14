#include "language_menu.hpp"
#include "resource_notice.hpp"
#include "resolution_notice.hpp"
#include "update_notice.hpp"
#include "gpu.hpp"
#include "game_viewport.hpp"
#ifdef DIRECT_RECOVERED_PACKET
#include "emote_recovery_facade.h"
#endif
#include "fallback_menu.hpp"
#include "font_settings_menu.hpp"
#include "cpu3_setting.hpp"
#include "clock_settings_menu.hpp"
#include "launcher_settings_menu.hpp"
#include "launcher_about.hpp"
#include "launcher_library.hpp"
#include "launcher_icon_cache.hpp"
#include "cache_hud.hpp"
#include "performance_hud.hpp"
#include "debug_settings.hpp"
#include "dmr_startup.h"
#include "log_settings.hpp"
#include "loading_ps_guard.hpp"
#include "loading_progress.hpp"
#include "loading_diagnostics.hpp"
#include "large_image_cache.hpp"
#include "large_image_menu.hpp"
#include "image_compression_menu.hpp"
#include <psp2/shellutil.h>
#include "diagnostic_io.hpp"
#include "log_queue.hpp"
#include "game_library.hpp"
#include "game_platform.hpp"
#include "game_settings_menu.hpp"
#include "cpu_cache_menu.hpp"
#include "ogv_cache_menu.hpp"
#include "psb_cache_menu.hpp"
#include "image_cache_menu.hpp"
#include "psb_cache_auto.hpp"
#include "toolbar_settings.hpp"
#include "media_gxm.hpp"
#include "script_dialog.hpp"
#include "runtime_api.h"
extern "C" {
#include "files.h"
#include "cpu_affinity.h"
#include "video.h"
#include <libavutil/log.h>
}
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/appmgr.h>
#include <psp2/power.h>
#include <psp2/apputil.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <pthread.h>
#include <memory>
#include <string>
#ifdef DIRECT_HEAP_DIAGNOSTICS
#include <malloc.h>
#endif

extern "C" { extern unsigned int _newlib_heap_size_user;
void art3m1s_gxm_finish_host_frame();void art3m1s_gxm_reset_readback();
void art3m1s_gxm_frame_begin(uint32_t,uint32_t);
int art3m1s_gxm_frame_has_content();void art3m1s_gxm_loading_frame(int);
#ifdef ART3M1S_HOST_CPU3
void art3m1s_register_worker_init_callback(void (*)(const char*));
#endif
int art3m1s_runtime_prepare_gxm_textures(void*);
int art3m1s_emote_source_cache_configure(unsigned,unsigned);
int art3m1s_image_cache_configure(unsigned,unsigned,unsigned);
#ifdef DIRECT_RECOVERED_PACKET
int art3m1s_runtime_set_emote_backend(void*,int);
int art3m1s_runtime_benchmark_load_save(void*,const char*);
#endif
void host_prepare_effect_cache(void*);
int art3m1s_runtime_effect_pan_active(const void*);
int art3m1s_runtime_emote_active(const void*);
int art3m1s_runtime_particle_active(const void*);
int art3m1s_runtime_image_mask_active(const void*);
int art3m1s_runtime_set_message_font_sizes(void*,int,uint32_t,uint32_t);
int art3m1s_runtime_set_cpu_image_compression(void*,int,int,uint32_t,int,uint32_t,int,uint32_t,const char*);
void art3m1s_runtime_set_profiler_enabled(const void*,int);
#ifdef DIRECT_SEMANTIC_CONTROLS
uint32_t art3m1s_runtime_host_action_key(const void*,uint32_t);
int art3m1s_runtime_has_native_host_menu(const void*);
int art3m1s_runtime_host_menu_context(const void*);
#endif
#ifdef DIRECT_TEXT_EPOCH_CANDIDATE
void art3m1s_runtime_set_text_epoch_enabled(void*,int);
#endif
#ifdef DIRECT_SCENE_ORDER_CANDIDATE
void art3m1s_runtime_set_scene_order_cache_enabled(void*,int);
#endif
#if defined(DIRECT_MESSAGE_CANDIDATE) || defined(DIRECT_MESSAGE_INPUT_CANDIDATE)
void art3m1s_runtime_set_message_cache_enabled(void*,int);
#endif
#ifdef DIRECT_HISTORY_CANDIDATE
void art3m1s_runtime_set_history_cache_enabled(void*,int);
#endif
#ifdef DIRECT_KEYLESS_CANDIDATE
void art3m1s_runtime_set_gxm_keyless_enabled(void*,int);
#endif
#ifdef DIRECT_TEXT_LAYOUT_CANDIDATE
void art3m1s_runtime_set_text_layout_cache_enabled(void*,int);
#ifdef DIRECT_TEXT_COMMAND_CANDIDATE
void art3m1s_runtime_set_text_command_cache_enabled(void*,int);
#endif
#endif
int art3m1s_runtime_profiler_snapshot(const void*,uint8_t*,uint32_t); }
namespace {
FILE* output=nullptr;
bool logActive=true;
const char* logSettingsPath="ux0:data/art3m1s-gxm/log-settings.txt";
const char* clockSettingsPath="ux0:data/art3m1s-gxm/cpu-clock.conf";
direct::ClockPolicy cpuClock{scePowerGetArmClockFrequency,scePowerSetArmClockFrequency};
direct::ClockPolicy es4Clock{scePowerGetGpuClockFrequency,scePowerSetGpuClockFrequency};
direct::ClockSettings current_clock_settings(){return {cpuClock.settings.global,cpuClock.settings.ogv,es4Clock.settings.global,es4Clock.settings.ogv,cpuClock.settings.effectPan,es4Clock.settings.effectPan,cpuClock.settings.emote,es4Clock.settings.emote,cpuClock.settings.particle,es4Clock.settings.particle,cpuClock.settings.mask,es4Clock.settings.mask,cpuClock.settings.skip,es4Clock.settings.skip};}
void configure_clocks(direct::ClockSettings value){
    cpuClock.configure({value.global,value.ogv,value.effectPanCpu,value.emoteCpu,value.particleCpu,value.maskCpu,value.skipCpu});
    es4Clock.configure({value.es4Global,value.es4Ogv,value.effectPanEs4,value.emoteEs4,value.particleEs4,value.maskEs4,value.skipEs4});
}
void report_cpu_clock(const char* reason){
    direct::log("[cpu-clock] reason=%s global=%d ogv=%d video=%d requested=%d actual=%d result=%08x baseline=%d effect_pan_enabled=%d effect_pan_active=%d emote_mhz=%d emote_active=%d particle_mhz=%d particle_active=%d mask_mhz=%d mask_active=%d",
        reason,cpuClock.settings.global,cpuClock.settings.ogv,int(cpuClock.video),cpuClock.requested,
        cpuClock.actual,unsigned(cpuClock.result),cpuClock.baseline,int(cpuClock.settings.effectPan!=0),int(cpuClock.effectPan),cpuClock.settings.emote,int(cpuClock.emote),cpuClock.settings.particle,int(cpuClock.particle),cpuClock.settings.mask,int(cpuClock.mask));
    direct::log("[es4-clock] reason=%s global=%d ogv=%d video=%d requested=%d actual=%d result=%08x baseline=%d effect_pan_enabled=%d effect_pan_active=%d emote_mhz=%d emote_active=%d particle_mhz=%d particle_active=%d mask_mhz=%d mask_active=%d",
        reason,es4Clock.settings.global,es4Clock.settings.ogv,int(es4Clock.video),es4Clock.requested,
        es4Clock.actual,unsigned(es4Clock.result),es4Clock.baseline,int(es4Clock.settings.effectPan!=0),int(es4Clock.effectPan),es4Clock.settings.emote,int(es4Clock.emote),es4Clock.settings.particle,int(es4Clock.particle),es4Clock.settings.mask,int(es4Clock.mask));
}
void scene_clock_active(bool pan,bool emote,bool particle,bool mask=false){
    const bool maskChanged=cpuClock.mask!=mask||es4Clock.mask!=mask;
    const bool particleChanged=cpuClock.particle!=particle||es4Clock.particle!=particle;
    const bool modelChanged=cpuClock.emote!=emote||es4Clock.emote!=emote;
    bool changed=cpuClock.scene_active(pan,emote,particle,mask);
    changed=es4Clock.scene_active(pan,emote,particle,mask)||changed;
    if(changed)report_cpu_clock(maskChanged?(mask?"image-mask-start":"image-mask-stop"):particleChanged?(particle?"particle-start":"particle-stop"):modelChanged?(emote?"emote-start":"emote-stop"):(pan?"effect-pan-start":"effect-pan-stop"));
}
LogQueue logQueue;
void log_sink(const char* data,size_t size,bool flush){
    if(flush){if(output)std::fflush(output);direct::refresh_diagnostic_gates();}
    else if(output)std::fwrite(data,1,size,output);
}
void flush_log(){logQueue.flush();}
void report_log_timing(){
    auto t=logQueue.stats();
    direct::log("[log-async] queued=%u dropped=%llu truncated=%llu max_write_us=%llu max_flush_refresh_us=%llu; lifetime worker I/O incl. gate refresh, no producer storage waits",
        t.queued,(unsigned long long)t.dropped,(unsigned long long)t.truncated,
        (unsigned long long)t.maxWrite,(unsigned long long)t.maxFlush);
}
std::atomic<int> archiveDone{0},archiveTotal{0};
void media_log(void* c,int level,const char* format,va_list args){
    if(!logActive)return;
    if(level>av_log_get_level())return;
    // Keep FFmpeg chatter filtered, but retain the host diagnostics needed to
    // distinguish finished speech from continuing decoder/render workload.
    bool videoTrace=false;
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
    videoTrace=std::strncmp(format,"[video",6)==0;
#endif
    if(level>AV_LOG_WARNING&&!videoTrace&&std::strncmp(format,"[audio",6)&&std::strncmp(format,"[thread-perf]",13)&&std::strncmp(format,"[thread-watch]",14)&&std::strncmp(format,"[cpu3-",6))return;
    char line[4096];thread_local int prefix=1;av_log_format_line(c,level,format,args,line,sizeof(line),&prefix);direct::log("[media] %s",line);}
direct::LoadingDiagnostics loadingDiagnostics;
void core_log(const char* level,const char* text){loadingDiagnostics.record(level,text);direct::log("[core:%s] %s",level?level:"?",text?text:"");}
std::vector<uint8_t> read_ini(const std::string& path){
    std::vector<uint8_t> bytes;FILE* f=std::fopen(path.c_str(),"rb");
    if(f){std::fseek(f,0,SEEK_END);long n=std::ftell(f);std::rewind(f);if(n>0&&n<16*1024*1024){bytes.resize(n);if(std::fread(bytes.data(),1,n,f)!=size_t(n))bytes.clear();}std::fclose(f);}
    if(bytes.empty()){int n=host_read("system.ini",nullptr,0,-1);if(n>0&&n<16*1024*1024){bytes.resize(n);if(host_read("system.ini",bytes.data(),n,0)!=n)bytes.clear();}}return bytes;
}
const std::string fontSettingsDirectory=std::string(art3m1s::kDataRoot)+"/font-settings";
std::string platform_directory(const art3m1s::GameEntry& entry,bool create=false) {
    if(!entry.bundled)return entry.path;
    const auto root=std::string(art3m1s::kDataRoot)+"/game-settings";
    const auto path=root+"/"+entry.id;
    if(create){sceIoMkdir(root.c_str(),0777);sceIoMkdir(path.c_str(),0777);}
    return path;
}
int shellEventsResult=-1;
int lock_loading_ps(){return shellEventsResult<0?shellEventsResult:sceShellUtilLock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);}
int unlock_loading_ps(){return sceShellUtilUnlock(SCE_SHELL_UTIL_LOCK_TYPE_PS_BTN);}
void report_loading_ps(const char* action,int result){direct::log("[loading-ps] action=%s result=%08x at_us=%llu",action,unsigned(result),(unsigned long long)sceKernelGetProcessTimeWide());}
struct Game {
    direct::ResolutionNotice resolutionNotice;
    bool resolutionChecked=false;
    const char* selectedPlatform=nullptr;
    direct::LoadingProgress loading;
    direct::LoadingIssue loadingIssue;
    bool loadingIssueArmed=false,loadingIssueRelease=false;
    std::vector<std::string> loadingIssueLines;
    bool collect_loading_issue(){
        if(!loading.pending||loadingIssue)return bool(loadingIssue);
        loadingIssue=loadingDiagnostics.snapshot();
        if(!loadingIssue)return false;
        loadingIssueArmed=false;loadingIssueLines.clear();
        // Show bounded UTF-8 lines; complete diagnostics remain in host.log.
        for(unsigned i=0;i<loadingIssue.count;i++){
            const auto& text=loadingIssue.details[i];size_t pos=0;
            const unsigned rows=loadingIssue.fatal?8:2;
            for(unsigned row=0;row<rows&&pos<text.size();row++){
                std::string line;unsigned chars=0;
                while(pos<text.size()&&chars<48){
                    unsigned char c=text[pos];size_t n=c<0x80?1:c<0xe0?2:c<0xf0?3:4;
                    if(c=='\n'||c=='\r'){++pos;if(!line.empty())break;continue;}
                    n=std::min(n,text.size()-pos);line.append(text,pos,n);pos+=n;++chars;
                }
                if(row+1==rows&&pos<text.size())line+="...";
                if(!line.empty())loadingIssueLines.push_back(std::move(line));
            }
        }
        loadingPs.finish("loading-notice");return true;
    }
    bool loading_issue_input(const SceCtrlData& pad,const SceTouchData& touch){
        if(loadingIssueRelease){
            buttons=pad.buttons;touched=touch.reportNum>0;last=sceKernelGetProcessTimeWide();
            if(!pad.buttons&&!touch.reportNum)loadingIssueRelease=false;
            return true;
        }
        if(!collect_loading_issue())return false;
        if(!loadingIssueArmed){if(!pad.buttons&&!touch.reportNum)loadingIssueArmed=true;return true;}
        bool cancel=pad.buttons&SCE_CTRL_CROSS,accept=pad.buttons&SCE_CTRL_CIRCLE;
        if(touch.reportNum){int x=touch.report[0].x/2,y=touch.report[0].y/2;
            if(y>=440&&y<500){cancel|=x>=48&&x<448;accept|=x>=512&&x<912;}}
        if(cancel)leaving=true;
        else if(accept&&!loadingIssue.fatal){loadingDiagnostics.ignore_resources();loadingIssue={};loadingIssueLines.clear();loadingIssueRelease=true;}
        last=sceKernelGetProcessTimeWide();return true;
    }
    const char* loading_issue_title()const{return loadingIssue.fatal?"启动脚本出错":"加载资源缺失或损坏";}
    void prepare_loading_issue(){
        direct::ui_prepare(loading_issue_title(),28);
        direct::ui_prepare(loadingIssue.fatal?"已停止重复执行，请检查脚本或资源包。":"以下资源无法加载，继续可能出现缺图。",20);
        direct::ui_prepare("最多显示 4 项，完整信息见 host.log。",18);
        direct::ui_prepare("× 返回游戏列表",22);if(!loadingIssue.fatal)direct::ui_prepare("○ 继续加载",22);
        for(const auto& line:loadingIssueLines)direct::menu_prepare(line.c_str(),18);
    }
    void draw_loading_issue(){
        direct::rect(0,0,960,544,0x101b2bff);
        direct::ui_text(48,72,28,loading_issue_title(),0xffbd80ff);
        direct::ui_text(48,112,20,loadingIssue.fatal?"已停止重复执行，请检查脚本或资源包。":"以下资源无法加载，继续可能出现缺图。");
        for(size_t i=0;i<loadingIssueLines.size();i++)direct::menu_text(48,155+float(i)*29,18,loadingIssueLines[i].c_str());
        direct::ui_text(48,414,18,"最多显示 4 项，完整信息见 host.log。",0x9aabbaff);
        direct::rect(48,440,400,60,0x1c2838ff);direct::ui_text(76,479,22,"× 返回游戏列表");
        if(!loadingIssue.fatal){direct::rect(512,440,400,60,0x286482ff);direct::ui_text(546,479,22,"○ 继续加载");}
    }
    uint64_t loadingPresentedAt=0;
    bool showingShader=false;
    float largeFraction=0;bool showingLargeImage=false;unsigned largeDone=0,largeTotal=0;int largeStage=0;std::string largeFile;uint64_t largePresented=0;
    const char* large_label()const{return largeStage==4?"正在解码图片":largeStage==0?"正在检查大图缓存":largeStage==1?"正在压缩大图":largeStage==2?"正在保存大图缓存":"大图已就绪";}
    void large_progress(const char* name,unsigned done,unsigned total,int stage){
        if(!loading.pending){direct::image_progress_panel(name,done,total,stage);sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);return;}
        if(direct::in_scene())return;
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
        showingLargeImage=true;showingShader=false;largeFraction=total?float(done)/total:0;largeDone=stage==1?done/1000:done;largeTotal=stage==1?total/1000:total;largeStage=stage;largeFile=name?name:"";
        auto slash=largeFile.find_last_of("/\\");if(slash!=std::string::npos)largeFile.erase(0,slash+1);
        auto now=sceKernelGetProcessTimeWide();if(done&&stage==1&&now-largePresented<150000)return;
        prepare_loading();direct::begin(true);draw_loading();direct::end();art3m1s_gxm_loading_frame(1);largePresented=now;
    }
    const char* loading_label()const{
        switch(loading.stage){
        case direct::LoadingProgress::Archives:return "正在读取资源索引";
        case direct::LoadingProgress::Engine:return "正在初始化引擎与字体";
        case direct::LoadingProgress::Script:return "正在执行启动脚本";
        default:return "正在准备首帧与纹理";
        }
    }
    void loading_stage(direct::LoadingProgress::Stage next,bool present=false){
        if(!loading.pending)return;
        const auto now=sceKernelGetProcessTimeWide();
        const bool changed=loading.advance(next,now);
        if(changed)direct::log("[loading-stage] stage=%d elapsed_us=%llu",int(next),(unsigned long long)(now-loading.started));
        showingShader=false;showingLargeImage=false;
        if(present&&!direct::in_scene()&&(changed||now-loadingPresentedAt>=100000)){
            prepare_loading();direct::begin(true);draw_loading();direct::end();art3m1s_gxm_loading_frame(1);
            loadingPresentedAt=now;
        }
    }
    void prepare_loading(){
        direct::ui_prepare("正在加载游戏",24);direct::menu_prepare(entry.title.c_str(),22);
        direct::ui_prepare(loading_label(),24);
        direct::ui_prepare("资源索引  引擎初始化  启动脚本  首帧准备",18);
        direct::ui_prepare("已用时 秒 0123456789 / .  首次加载可能较慢，请稍候",20);
        if(showingLargeImage){direct::ui_prepare(large_label(),20);direct::menu_prepare(largeFile.c_str(),18);direct::ui_prepare("0123456789 /",18);}
        if(showingShader){direct::ui_prepare(shader_progress_label(),20);direct::menu_prepare(shaderProgress.file.c_str(),18);
            direct::ui_prepare("本批 Shader / 0123456789 失败 跳过",18);}
    }
    void draw_loading(){
        const auto now=sceKernelGetProcessTimeWide();
        direct::rect(0,0,960,544,0x101b2bff);
        direct::ui_text(48,90,24,"正在加载游戏");direct::menu_text(48,138,22,entry.title.c_str());
        direct::ui_text(48,198,24,loading_label());
        const char* stages[]={"资源索引","引擎初始化","启动脚本","首帧准备"};
        for(int i=0;i<4;i++){
            const float x=48+i*218;
            direct::rect(x,226,210,12,i<int(loading.stage)?0x50c3ebff:0x293748ff);
            if(i==int(loading.stage)){
                if(i==0&&archiveTotal>0)direct::rect(x,226,210*loading.fraction(archiveDone.load(),archiveTotal.load())*4,12,0x50c3ebff);
                else { // Indeterminate work stays within its milestone, never fake 100%.
                    const float offset=float((now-loading.stageStarted)%1600000)/1600000*154;
                    direct::rect(x+offset,226,56,12,0x50c3ebff);
                }
            }
            direct::ui_text(x,266,18,stages[i],i==int(loading.stage)?0xffffffff:0x9aabbaFF);
        }
        char line[160];std::snprintf(line,sizeof(line),direct::ui_translate("已用时 %.1f 秒"),double(now-loading.started)/1000000);
        direct::ui_text(48,314,20,line);
        if(showingLargeImage){
            direct::ui_text(48,354,20,large_label());std::snprintf(line,sizeof(line),"%u / %u",largeDone,largeTotal);direct::ui_text(48,388,18,line);direct::menu_text(48,419,18,largeFile.c_str());
            direct::rect(48,442,864,10,0x293748ff);if(largeTotal)direct::rect(48,442,864*largeFraction,10,0x50c3ebff);
        }else if(showingShader){
            direct::ui_text(48,354,20,shader_progress_label());
            std::snprintf(line,sizeof(line),direct::ui_translate("本批 Shader %u / %u    失败 %u    跳过 %u"),shaderProgress.done,shaderProgress.total,shaderProgress.failed,shaderProgress.skipped);
            direct::ui_text(48,388,18,line);direct::menu_text(48,419,18,shaderProgress.file.c_str());
            direct::rect(48,442,864,10,0x293748ff);
            direct::rect(48,442,864*shaderProgress.fraction(),10,0x50c3ebff);
        }else if(loading.stage==direct::LoadingProgress::Archives&&archiveTotal>0){
            std::snprintf(line,sizeof(line),"%u / %u",unsigned(archiveDone.load()),unsigned(archiveTotal.load()));direct::ui_text(48,354,20,line);
        }
        direct::ui_text(48,482,20,"首次加载可能较慢，请稍候",0x9aabbaff);
    }
    direct::ShaderProgress shaderProgress;
    uint64_t shaderProgressPresentedAt=0;
    bool shaderProgressPresented=false;
    void shader_progress(unsigned done,unsigned total,const char* file,direct::ShaderStage stage){
        // Startup only, on the owner thread, outside all renderer scenes. Never
        // call back into the Rust runtime or pump input from this callback.
        if(!loading.pending||direct::in_scene())return;
        shaderProgress.update(done,total,file,stage);
        showingShader=true;showingLargeImage=false;
        const auto now=sceKernelGetProcessTimeWide();
        if(!shaderProgress.should_present(now,shaderProgressPresentedAt,!shaderProgressPresented))return;
        prepare_loading();direct::begin(true);draw_loading();direct::end();art3m1s_gxm_loading_frame(1);
        shaderProgressPresentedAt=now;shaderProgressPresented=true;
        direct::log("[shader-progress] done=%u total=%u failed=%u skipped=%u stage=%d file=%s",shaderProgress.done,shaderProgress.total,shaderProgress.failed,shaderProgress.skipped,int(stage),shaderProgress.file.c_str());
    }
    const char* shader_progress_label()const{
        switch(shaderProgress.stage){
        case direct::ShaderStage::Read:return "正在读取 Shader";
        case direct::ShaderStage::Ready:return "Shader 已就绪";
        case direct::ShaderStage::Failed:return "Shader 加载失败";
        case direct::ShaderStage::Builtin:return "正在加载内置 Shader";
        case direct::ShaderStage::Source:return "正在转换 Shader 源码";
        case direct::ShaderStage::Cache:return "正在检查 Shader 缓存";
        case direct::ShaderStage::Compile:return "正在编译 Shader";
        case direct::ShaderStage::CacheHit:return "Shader 缓存已命中";
        case direct::ShaderStage::Batch:return "正在准备 Shader";
        case direct::ShaderStage::Skipped:return "跳过不支持的 Shader";
        case direct::ShaderStage::BatchDone:return "Shader 处理完成";
        case direct::ShaderStage::Save:return "正在保存 Shader 缓存";
        }return "正在准备 Shader";
    }
    direct::LoadingPsGuard loadingPs{lock_loading_ps,unlock_loading_ps,report_loading_ps};
    bool gameFrameDrawn=false,loadingDisplayDrained=false,runtimeAdvanced=false;
    void loading_frame_complete(uint64_t now){
        if(loading.pending&&loadingDiagnostics.snapshot()){loadingPs.finish("loading-notice");return;}
        if(!error.empty())loadingPs.finish("load-failed");
        else if(gameFrameDrawn&&!loadingDisplayDrained){
            // One-time drain: do not release PS while the first game frame is
            // merely queued behind a loading frame. Never wait here in gameplay.
            int r=sceGxmDisplayQueueFinish();loadingDisplayDrained=true;
            if(r<0){report_loading_ps("display-drain-failed",r);error="首帧显示失败";}
            loadingPs.finish(r>=0?"first-game-frame":"display-failed");
            direct::log("[loading-complete] elapsed_us=%llu empty_frames=%u drain=%08x",(unsigned long long)(now-loading.started),loading.emptyFrames,unsigned(r));
            if(r>=0){loading.presented(now);loadingDiagnostics.end();}
            direct::menu_release();
        }
        loadingPs.poll(now);
    }
    direct::FontSettings fontSettings;direct::FontSettingsMenu fontMenu;bool fontMenuOpen=false;
    std::string settings_path() const { return direct::font_settings_path(fontSettingsDirectory,entry.id); }
    bool apply_font_settings(const direct::FontSettings& value){
        return art3m1s_runtime_set_message_font_sizes_with_choice(runtime,int(value.enabled),value.name,value.dialogue,value.japanese,value.choice)!=0 &&
            art3m1s_runtime_set_backlog_font_size(runtime,value.backlog)!=0 &&
            art3m1s_runtime_set_message_position(runtime,int(value.positionEnabled),int(value.hideJapanese),
                value.chineseX,value.chineseY,value.japaneseX,value.japaneseY)!=0;
    }
    art3m1s::GameEntry entry;void* runtime=nullptr;pthread_t worker{};bool joining=false,leaving=false;
    std::atomic<int> result{-999};int phase=0;std::string error;uint64_t last=0;uint32_t buttons=0;bool touched=false;
    bool rightClickStartConsumed=false;
    int mouseX=480,mouseY=272;
    bool tracing=false,traceRequested=false;uint64_t traceAt=0,tracePollAt=0,logicMax=0,prepareMax=0;unsigned slowTicks=0;
#ifdef DIRECT_TEXT_EPOCH_CANDIDATE
    bool textEpoch=true;uint64_t textEpochPollAt=0;
    void update_text_epoch(uint64_t now,bool initial=false){
        if(!initial&&now-textEpochPollAt<1000000)return;
        textEpochPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/text-epoch.off",&stat)<0;
        if(!initial&&enabled==textEpoch)return;
        textEpoch=enabled;art3m1s_runtime_set_text_epoch_enabled(runtime,int(enabled));
        direct::log("[text-epoch-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
#ifdef DIRECT_SCENE_ORDER_CANDIDATE
    bool sceneOrderCache=true;uint64_t sceneOrderPollAt=0;
    void update_scene_order_cache(uint64_t now,bool initial=false){
        if(!initial&&now-sceneOrderPollAt<1000000)return;
        sceneOrderPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/scene-order-cache.off",&stat)<0;
        if(!initial&&enabled==sceneOrderCache)return;
        sceneOrderCache=enabled;art3m1s_runtime_set_scene_order_cache_enabled(runtime,int(enabled));
        direct::log("[scene-order-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
#if defined(DIRECT_MESSAGE_CANDIDATE) || defined(DIRECT_MESSAGE_INPUT_CANDIDATE)
    bool messageCache=true;uint64_t messagePollAt=0;
    void update_message_cache(uint64_t now,bool initial=false){
        if(!initial&&now-messagePollAt<1000000)return;
        messagePollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/message-cache.off",&stat)<0;
        if(!initial&&enabled==messageCache)return;
        messageCache=enabled;art3m1s_runtime_set_message_cache_enabled(runtime,int(enabled));
        direct::log("[message-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
#ifdef DIRECT_HISTORY_CANDIDATE
    bool historyCache=true;uint64_t historyPollAt=0;
    void update_history_cache(uint64_t now,bool initial=false){
        if(!initial&&now-historyPollAt<1000000)return;
        historyPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/history-cache.off",&stat)<0;
        if(!initial&&enabled==historyCache)return;
        historyCache=enabled;art3m1s_runtime_set_history_cache_enabled(runtime,int(enabled));
        direct::log("[history-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
    bool deferredFinish=false;uint64_t deferredPollAt=0;
    void update_deferred_finish(uint64_t now,bool initial=false){
        if(!initial&&now-deferredPollAt<1000000)return;
        deferredPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/gxm-deferred-finish.off",&stat)<0;
        if(!initial&&enabled==deferredFinish)return;
        // Called on the owner thread before begin; disabling drains pending work.
        if(!direct::set_deferred_finish(enabled)){direct::log("deferred wait gate refused in active scene");return;}
        deferredFinish=enabled;
        direct::log("[deferred-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; all resource guards remain active",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
#ifdef DIRECT_TEXT_LAYOUT_CANDIDATE
#ifdef DIRECT_TEXT_COMMAND_CANDIDATE
#ifdef DIRECT_KEYLESS_CANDIDATE
    bool keyless=true;uint64_t keylessPollAt=0;
    void update_keyless(uint64_t now,bool initial=false){
        if(!initial&&now-keylessPollAt<1000000)return;
        keylessPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/gxm-keyless.off",&stat)<0;
        if(!initial&&enabled==keyless)return;
        keyless=enabled;art3m1s_runtime_set_gxm_keyless_enabled(runtime,int(enabled));
        direct::log("[keyless-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
    bool commandCache=true;uint64_t commandPollAt=0;
    void update_command_cache(uint64_t now,bool initial=false){
        if(!initial&&now-commandPollAt<1000000)return;
        commandPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/text-command-cache.off",&stat)<0;
        if(!initial&&enabled==commandCache)return;
        commandCache=enabled;art3m1s_runtime_set_text_command_cache_enabled(runtime,int(enabled));
        direct::log("[command-cache-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
    bool layoutCache=true;uint64_t layoutPollAt=0;
    void update_layout_cache(uint64_t now,bool initial=false){
        if(!initial&&now-layoutPollAt<1000000)return;
        layoutPollAt=now;SceIoStat stat{};
        bool enabled=direct::diagnostic_stat("ux0:data/art3m1s-gxm/text-layout-cache.off",&stat)<0;
        if(!initial&&enabled==layoutCache)return;
        layoutCache=enabled;art3m1s_runtime_set_text_layout_cache_enabled(runtime,int(enabled));
        direct::log("[layout-cache-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard crossing windows",
            (unsigned long long)now,int(enabled),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
#endif
    explicit Game(art3m1s::GameEntry e):entry(std::move(e)){loadingDiagnostics.begin();loading.begin(sceKernelGetProcessTimeWide());loadingPs.begin(loading.started);archiveDone=0;archiveTotal=0;art3m1s_gxm_reset_readback();art3m1s_gxm_loading_frame(1);
        direct::largeImageProgressContext=this;direct::largeImageProgress=[](void* p,const char* n,unsigned d,unsigned t,int s){static_cast<Game*>(p)->large_progress(n,d,t,s);};
        direct::shaderProgressContext=this;
        direct::shaderProgressCallback=[](void* p,unsigned done,unsigned total,const char* file,direct::ShaderStage stage){static_cast<Game*>(p)->shader_progress(done,total,file,stage);};}
    static void* load(void* p){host_background_thread_enter("archive-loader");auto* g=static_cast<Game*>(p);std::string save=std::string(art3m1s::kDataRoot)+"/saves/"+g->entry.id;
        if(!g->entry.matching_exe.empty()||!g->entry.exe_candidates.empty()){
            sceIoMkdir((std::string(art3m1s::kDataRoot)+"/icon-cache").c_str(),0777);
            const bool icon=direct::launcher_icon_generate_cache(g->entry);
            direct::log("[launcher-icon] id=%s generated_or_cached=%d",g->entry.id.c_str(),int(icon));
        }
        sceIoMkdir((std::string(art3m1s::kDataRoot)+"/saves").c_str(),0777);g->result=host_files_open(g->entry.path.c_str(),save.c_str());archiveDone=archiveTotal.load();return nullptr;}
    ~Game(){loadingDiagnostics.end();direct::largeImageProgress=nullptr;direct::largeImageProgressContext=nullptr;direct::shaderProgressCallback=nullptr;direct::shaderProgressContext=nullptr;loadingPs.finish("game-destroy");loadingPs.poll(sceKernelGetProcessTimeWide());if(joining)pthread_join(worker,nullptr);art3m1s_gxm_reset_readback();script_dialog_detach();gxm_media_detach();gxm_media_pump();direct::wait();
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
        direct::set_deferred_finish(false); // Return launcher rendering to end waits.
#endif
        if(runtime)art3m1s_runtime_destroy(runtime);
#ifdef DIRECT_RECOVERED_PACKET
        // Core destruction queues leases; destroy them while the host GPU is alive.
        art3m1s_recovery_shutdown();
#endif
        direct::release_game_resources();
        host_files_close();
        direct::large_image_configure(false,"",30,{},"");
        direct::menu_release();direct::fallback_menu_release();direct::log("game resources released");}
    std::string benchmarkSave,benchmarkToken;uint64_t benchmarkBoot=0,benchmarkPoll=0;bool benchmarkDone=false;
    void benchmark_tick(uint64_t now){
#ifdef DIRECT_RECOVERED_PACKET
        if(benchmarkSave.empty()||benchmarkDone||now-benchmarkBoot<8000000||now-benchmarkPoll<1000000)return;
        benchmarkPoll=now;int result=art3m1s_runtime_benchmark_load_save(runtime,benchmarkSave.c_str());
        if(result||now-benchmarkBoot>45000000){benchmarkDone=true;
            direct::log("[save-bench] load_result=%d at_us=%llu game=%s file=%s token=%s",result,(unsigned long long)now,entry.id.c_str(),benchmarkSave.c_str(),benchmarkToken.c_str());}
#endif
    }
    void boot(){
        loading_stage(direct::LoadingProgress::Engine,true);
        direct::external_shared_cache_root(std::string(art3m1s::kDataRoot)+"/shader-cache");
        if(entry.bundled){
            const auto base=std::string(art3m1s::kDataRoot)+"/shader-cache";
            sceIoMkdir(base.c_str(),0777);
            direct::external_cache_root(base+"/"+entry.id);
        }else direct::external_cache_root(entry.path+"/shader-cache");
        std::string largeRoot=entry.path+"/texture-cache";
        // Bundled assets live under the read-only application mount.
        if(entry.bundled){
            const auto base=std::string(art3m1s::kDataRoot)+"/texture-cache";
            sceIoMkdir(base.c_str(),0777);largeRoot=base+"/"+entry.id;
        }
        direct::large_image_configure(direct::load_large_image_settings(fontSettingsDirectory,entry.id),largeRoot,direct::load_large_image_threshold_settings(fontSettingsDirectory,entry.id),direct::load_large_image_scope(direct::large_image_scope_path(fontSettingsDirectory,entry.id)),entry.path);
        art3m1s_register_log_callback(core_log);art3m1s_register_normalized_file_reader(host_read);art3m1s_register_file_writer(host_write);art3m1s_register_file_delete(host_delete);
        art3m1s_register_file_stat(host_file_stat);
        direct::large_image_pregenerate(entry.path,host_read);
        loading_stage(direct::LoadingProgress::Engine,true);
        runtime=art3m1s_runtime_create(960,544,5);if(!runtime){error="无法创建运行时";return;}
        script_dialog_attach(runtime);
        const unsigned emoteBackend=direct::effective_emote_backend(direct::load_emote_backend_settings(fontSettingsDirectory,entry.id));
#ifdef DIRECT_RECOVERED_PACKET
        if(art3m1s_runtime_set_emote_backend(runtime,int(emoteBackend))!=1){error="无法应用emote引擎设置";return;}
#endif
        direct::log("[game-emote-backend] id=%s backend=%u",entry.id.c_str(),emoteBackend);
        const bool ignoreBackgroundAlpha=direct::load_background_alpha_settings(fontSettingsDirectory,entry.id);
        if(!art3m1s_runtime_set_ignore_background_alpha(runtime,ignoreBackgroundAlpha)){error="无法应用背景透明度设置";return;}
        direct::log("[game-background-alpha] ignore=%u",unsigned(ignoreBackgroundAlpha));
        const auto imageCache=direct::load_image_cache_settings(direct::image_cache_settings_path(fontSettingsDirectory,entry.id));
        if(!art3m1s_image_cache_configure(imageCache.luaCount,imageCache.readyMib,imageCache.idleMib)){error="无法应用图片缓存设置";return;}
        direct::log("[image-cache-policy] lua_count=%u ready_mib=%u idle_mib=%u shared_mib=192",imageCache.luaCount,imageCache.readyMib,imageCache.idleMib);
        const auto psbCachePath=direct::psb_cache_settings_path(fontSettingsDirectory,entry.id);
        auto psbCache=direct::load_psb_cache_settings(psbCachePath);
        if(psbCache.automatic){
            loading_stage(direct::LoadingProgress::Engine,true);
            direct::PsbCacheInventory inventory;
            if(host_files_visit_psb(direct::PsbCacheInventory::collect,&inventory)){
                std::vector<uint64_t> sizes;for(const auto& file:inventory.files)sizes.push_back(file.second);
                const auto estimate=direct::estimate_psb_cache(std::move(sizes));
                psbCache.auto_mib=estimate.mib;
                const bool saved=direct::save_psb_cache_settings(psbCachePath,psbCache);
                direct::log("[psb-cache-auto] files=%u trimmed_bytes=%.0f median_bytes=%.0f mib=%u saved=%d",unsigned(inventory.files.size()),double(estimate.trimmed),double(estimate.median),estimate.mib,int(saved));
            }else direct::log("[psb-cache-auto] incomplete inventory; using previous/default mib=%u",psbCache.capacity());
        }
        if(!art3m1s_emote_source_cache_configure(psbCache.groups,psbCache.capacity())){error="无法应用 PSB 缓存设置";return;}
        direct::log("[psb-cache-policy] count=%u mib=%u",psbCache.groups,psbCache.capacity());
        const auto ogvCache=direct::load_ogv_cache_settings(direct::ogv_cache_settings_path(fontSettingsDirectory,entry.id));
        if(!art3m1s_ogv_cache_configure(ogvCache.enabled,ogvCache.groups,ogvCache.mib)){error="无法应用 OGV 缓存设置";return;}
        direct::log("[ogv-cache-policy] enabled=%d groups=%u mib=%u",int(ogvCache.enabled),ogvCache.groups,ogvCache.mib);
        const auto cpuCache=direct::load_cpu_cache_settings(direct::cpu_cache_settings_path(fontSettingsDirectory,entry.id));
        const auto cpuFolders=direct::cpu_cache_folders(cpuCache);
        const bool cpuCacheEnabled=cpuCache.enabled&&direct::shared_surface_allowed();
        if(cpuCache.enabled&&!cpuCacheEnabled)direct::log("[cpu-image-cache-policy] direct surface validation unavailable; retaining ordinary PNG path");
        if(!art3m1s_runtime_set_cpu_image_compression(runtime,cpuCacheEnabled,cpuCache.sizeCheck,cpuCache.minKiB*1024,cpuCache.ratio,cpuCache.percent,cpuCache.runs,cpuCache.mean,cpuFolders.c_str())){error="无法应用 CPU 图片缓存设置";return;}
        direct::log("[cpu-image-cache-policy] enabled=%d size_check=%d min_kib=%u ratio=%d percent=%u runs=%d mean=%u folders=%u",int(cpuCache.enabled),int(cpuCache.sizeCheck),cpuCache.minKiB,int(cpuCache.ratio),cpuCache.percent,int(cpuCache.runs),cpuCache.mean,unsigned(cpuCache.folders.size()));
        const unsigned emoteMesh=direct::effective_emote_mesh(emoteBackend,direct::load_emote_mesh_settings(fontSettingsDirectory,entry.id));
#ifdef DIRECT_RECOVERED_PACKET
        const unsigned emoteGrid=direct::load_emote_grid_settings(fontSettingsDirectory,entry.id);
        if(!art3m1s_recovery_set_grid_steps(emoteGrid)){error="无法应用 E-mote 网格设置";return;}
        if(emoteBackend==2)direct::log("[recovered-emote] selected backend=2 grid=%u; legacy mesh preference unchanged",emoteGrid);
#endif
        if(!art3m1s_runtime_set_emote_mesh_ratio(runtime,emoteMesh/100.0f)){error="无法应用 E-mote Mesh 设置";return;}
        direct::log("[game-emote-mesh] ratio=%.2f",emoteMesh/100.0f);
        art3m1s_runtime_set_story_lookahead(runtime,direct::load_story_lookahead_settings(fontSettingsDirectory,entry.id));
        gxm_media_attach(runtime);
        gxm_media_command("audio_set_smoothing",direct::load_audio_fade_settings(fontSettingsDirectory,entry.id)?"{\"enabled\":true}":"{\"enabled\":false}");
        art3m1s_register_media_command_callback(gxm_media_command);auto ini=read_ini(entry.path+"/system.ini");
        const auto resolved=direct::resolve_game_platform(platform_directory(entry));
        const char* platform=selectedPlatform?selectedPlatform:resolved.name;
        const bool autoTables=direct::load_auto_platform_tables_settings(fontSettingsDirectory,entry.id);
        host_files_set_auto_platform_tables(autoTables);
        if(!ini.empty()) {
            std::string compatible(ini.begin(),ini.end());
            if(autoTables&&direct::add_platform_section(compatible,platform)) {
                ini.assign(compatible.begin(),compatible.end());
                direct::log("[game-platform-auto] id=%s generated in-memory %s ini section",entry.id.c_str(),platform);
            }
        }
        if(direct::load_resolution_override(fontSettingsDirectory,entry.id,false)){
            std::string adjusted(ini.begin(),ini.end());direct::override_ini_resolution(adjusted,platform);ini.assign(adjusted.begin(),adjusted.end());
        }
        const auto targetSize=direct::platform_resolution(std::string_view(ini.empty()?"":reinterpret_cast<const char*>(ini.data()),ini.size()),platform);
        direct::log("[game-table-policy] auto=%d target=%ux%u",int(autoTables),targetSize.width,targetSize.height);
        if(resolved.inferred||resolved.error)direct::log("[game-platform-default] id=%s platform=%s default=%d error=%d",
            entry.id.c_str(),platform,int(resolved.inferred),resolved.error);
        const int tableUpdate=host_files_prepare_platform_tables(platform,int(targetSize.width),int(targetSize.height));
        direct::log("[game-table-size] id=%s platform=%s vita=%ux%u updated=%d",entry.id.c_str(),platform,targetSize.width,targetSize.height,tableUpdate);
        direct::log("[game-platform] id=%s platform=%s",entry.id.c_str(),platform);
        if(ini.empty()){
            direct::log("[game-load-failed] stage=read-system-ini id=%s platform=%s; system.ini missing, empty or unreadable",entry.id.c_str(),platform);
            loadingDiagnostics.record("E","art3m1s_runtime_load_project_bytes: system.ini missing, empty or unreadable");
            error="加载游戏失败";return;
        }
        if(art3m1s_runtime_load_project_bytes(runtime,ini.data(),ini.size(),platform)!=0){error="加载游戏失败";return;}
        fontSettings=direct::load_font_settings(settings_path());
        toolbarHidden=direct::load_toolbar_settings(fontSettingsDirectory,entry.id);
        art3m1s_runtime_set_toolbar_hidden(runtime,toolbarHidden);
        direct::log("[game-toolbar] hidden=%u",unsigned(toolbarHidden));
        volumeBarHidden=direct::load_volume_bar_settings(fontSettingsDirectory,entry.id);
        art3m1s_runtime_set_dialogue_volume_hidden(runtime,volumeBarHidden);
        direct::log("[game-volume-bar] hidden=%u",unsigned(volumeBarHidden));
        if(!apply_font_settings(fontSettings))direct::log("[font-settings] initial application failed id=%s",entry.id.c_str());
        SceIoStat traceStat{};traceRequested=direct::diagnostic_stat("ux0:data/art3m1s-gxm/trace-nextline.flag",&traceStat)>=0;
        update_trace(sceKernelGetProcessTimeWide(),true);
#ifdef DIRECT_SCENE_ORDER_CANDIDATE
        update_scene_order_cache(sceKernelGetProcessTimeWide(),true);
#endif
#if defined(DIRECT_MESSAGE_CANDIDATE) || defined(DIRECT_MESSAGE_INPUT_CANDIDATE)
        update_message_cache(sceKernelGetProcessTimeWide(),true);
#endif
#ifdef DIRECT_TEXT_EPOCH_CANDIDATE
        update_text_epoch(sceKernelGetProcessTimeWide(),true);
#endif
#ifdef DIRECT_HISTORY_CANDIDATE
        update_history_cache(sceKernelGetProcessTimeWide(),true);
#endif
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
        update_deferred_finish(sceKernelGetProcessTimeWide(),true);
#endif
#ifdef DIRECT_TEXT_LAYOUT_CANDIDATE
        update_layout_cache(sceKernelGetProcessTimeWide(),true);
#ifdef DIRECT_TEXT_COMMAND_CANDIDATE
        update_command_cache(sceKernelGetProcessTimeWide(),true);
#ifdef DIRECT_KEYLESS_CANDIDATE
        update_keyless(sceKernelGetProcessTimeWide(),true);
#endif
#endif
#endif
        traceAt=last=sceKernelGetProcessTimeWide();phase=4;
#ifdef DIRECT_RECOVERED_PACKET
        // Exact game ID + save basename. No script injection or save writes.
        if(FILE* f=fopen("ux0:data/art3m1s-gxm/recovered-save-bench.txt","r")){
            char game[256]{},file[129]{},token[65]{};
            if(fscanf(f,"%255s %128s %64s",game,file,token)==3&&entry.id==game){benchmarkSave=file;benchmarkToken=token;benchmarkBoot=last;}
            fclose(f);
        }
#endif
        direct::log("game loaded: %s stage=%ux%u",entry.id.c_str(),art3m1s_runtime_stage_width(runtime),art3m1s_runtime_stage_height(runtime));
    }
    void update_trace(uint64_t now,bool initial=false){
        if(!initial&&now-tracePollAt<1000000)return;
        tracePollAt=now;SceIoStat stat{};
        traceRequested=direct::diagnostic_stat("ux0:data/art3m1s-gxm/trace-nextline.flag",&stat)>=0;
        bool enabled=traceRequested&&direct::diagnostic_stat("ux0:data/art3m1s-gxm/trace-nextline.off",&stat)<0;
        if(!initial&&enabled==tracing)return;
        tracing=enabled;art3m1s_runtime_set_profiler_enabled(runtime,tracing?1:0);
        traceAt=now;logicMax=prepareMax=slowTicks=0;
        direct::log("[profile-state] at_us=%llu enabled=%d arm=%d bus=%d gpu=%d xbar=%d; discard frame windows crossing this marker",
            (unsigned long long)now,int(tracing),scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    }
    bool toolbarHidden=false,volumeBarHidden=false,toolbarSaveFailed=false;
#ifdef DIRECT_SEMANTIC_CONTROLS
    bool hostMenu=false;int hostMenuItem=0;uint32_t menuPulse=0;
    bool menuPulseDown=false;
    bool menuTouchConsumed=false;
    uint32_t mappedKeys[9]{};
    uint64_t hostMenuOpenedAt=0;
    const uint32_t menuActions[8]={5,6,3,4,7,2,1,0};
    uint32_t menuKeys[8]{};
    void close_host_menu(){menuTouchConsumed=touched;fontMenuOpen=false;hostMenu=false;toolbarSaveFailed=false;hostMenuOpenedAt=0;direct::fallback_menu_release();last=sceKernelGetProcessTimeWide();}
    void host_menu_presented(){if(hostMenuOpenedAt){direct::log("[host-menu] first_frame_us=%llu; input observed to frame completion, includes waits",
        (unsigned long long)(sceKernelGetProcessTimeWide()-hostMenuOpenedAt));hostMenuOpenedAt=0;}}
    void host_menu_input(const SceCtrlData& pad,const SceTouchData& touch){
        uint32_t pressed=pad.buttons&~buttons;bool tap=touch.reportNum&&!touched;
        rightClickStartConsumed=(pad.buttons&SCE_CTRL_START)!=0;
        buttons=pad.buttons;touched=touch.reportNum>0;
        if(fontMenuOpen){
            int action=fontMenu.input(pressed,tap,touch);
            if(action<0){fontMenuOpen=false;return;}
            if(action>0){
                fontMenu.applyFailed=false;
                if(!apply_font_settings(fontMenu.value)){
                    direct::log("[font-settings-failed] stage=apply id=%s enabled=%d name=%u dialogue=%u",entry.id.c_str(),int(fontMenu.value.enabled),fontMenu.value.name,fontMenu.value.dialogue);
                    fontMenu.failed=true;fontMenu.applyFailed=true;return;}
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                if(!direct::save_font_settings(settings_path(),fontMenu.value)){
                    direct::log("[font-settings-failed] stage=write path=%s errno=%d",settings_path().c_str(),errno);
                    apply_font_settings(fontSettings);fontMenu.failed=true;return;}
                fontSettings=fontMenu.value;
                direct::log("[font-settings] id=%s override=%d name=%u dialogue=%u position=%d main=%d,%d sub=%d,%d hide_sub=%d",
                    entry.id.c_str(),int(fontSettings.enabled),fontSettings.name,fontSettings.dialogue,int(fontSettings.positionEnabled),
                    fontSettings.chineseX,fontSettings.chineseY,fontSettings.japaneseX,fontSettings.japaneseY,int(fontSettings.hideJapanese));
                close_host_menu();
            }return;
        }
        if(pressed&(SCE_CTRL_CROSS|SCE_CTRL_SQUARE)){close_host_menu();return;}
        if(pressed&SCE_CTRL_UP)hostMenuItem=(hostMenuItem+13)%14;
        if(pressed&SCE_CTRL_DOWN)hostMenuItem=(hostMenuItem+1)%14;
        bool choose=pressed&SCE_CTRL_CIRCLE;
        if(tap){int x=touch.report[0].x/2,y=touch.report[0].y/2;
            if(x>=240&&x<720&&y>=85&&y<477){hostMenuItem=(y-85)/28;choose=true;}}
        if((hostMenuItem>=8&&hostMenuItem<=11)&&(pressed&(SCE_CTRL_LEFT|SCE_CTRL_RIGHT)))choose=true;
        if(!choose)return;
        if(hostMenuItem==7){fontMenu={fontSettings};fontMenuOpen=true;return;}
        if(hostMenuItem==8){
            const bool next=!toolbarHidden;
            sceIoMkdir(fontSettingsDirectory.c_str(),0777);
            toolbarSaveFailed=!direct::save_toolbar_settings(fontSettingsDirectory,entry.id,next);
            if(!toolbarSaveFailed){toolbarHidden=next;art3m1s_runtime_set_toolbar_hidden(runtime,toolbarHidden);}
            direct::log("[game-toolbar-save] hidden=%u saved=%u source=host-menu",unsigned(next),unsigned(!toolbarSaveFailed));
            return;
        }
        if(hostMenuItem==9){
            const bool next=!volumeBarHidden;
            sceIoMkdir(fontSettingsDirectory.c_str(),0777);
            toolbarSaveFailed=!direct::save_volume_bar_settings(fontSettingsDirectory,entry.id,next);
            if(!toolbarSaveFailed){volumeBarHidden=next;art3m1s_runtime_set_dialogue_volume_hidden(runtime,next);}
            direct::log("[game-volume-bar-save] hidden=%u saved=%u source=host-menu",unsigned(next),unsigned(!toolbarSaveFailed));
            return;
        }
        if(hostMenuItem==10){toolbarSaveFailed=!direct::toggle_performance_hud();return;}
        if(hostMenuItem==11){toolbarSaveFailed=!direct::toggle_cache_hud();return;}
        if(hostMenuItem==12){close_host_menu();return;}
        if(hostMenuItem==13){
            direct::log("[host-menu] exit_game id=%s destination=game-selector",entry.id.c_str());
            close_host_menu();leaving=true;return;
        }
        uint32_t key=menuKeys[hostMenuItem];if(!key)return;
        close_host_menu();menuPulse=key;menuPulseDown=false;
        direct::log("[host-menu] action=%u key=%u",menuActions[hostMenuItem],key);
    }
#endif
    void input(const SceCtrlData& pad,const SceTouchData& touch){
        const uint32_t previousKeys=buttons&~(rightClickStartConsumed?SCE_CTRL_START:0u);
        const bool rightClick=(pad.buttons&(SCE_CTRL_LTRIGGER|SCE_CTRL_START))==(SCE_CTRL_LTRIGGER|SCE_CTRL_START);
        // Keep START consumed until released, even if L is released first.
        if(!(pad.buttons&SCE_CTRL_START))rightClickStartConsumed=false;
        else if(rightClick)rightClickStartConsumed=true;
        const uint32_t currentKeys=pad.buttons&~(rightClickStartConsumed?SCE_CTRL_START:0u);
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(menuPulse){
            // The host-menu frame does not tick the script. Deliver down/up on
            // separate script ticks, just like a physical key press.
            art3m1s_runtime_feed_key(runtime,menuPulse,menuPulseDown?0:1);
            if(menuPulseDown)menuPulse=0;
            menuPulseDown=!menuPulseDown;
        }
        if((pad.buttons&~buttons&SCE_CTRL_SQUARE)&&art3m1s_runtime_host_menu_context(runtime)
            &&(!art3m1s_runtime_has_native_host_menu(runtime)||(pad.buttons&SCE_CTRL_LTRIGGER))){
            hostMenuOpenedAt=sceKernelGetProcessTimeWide();
            for(auto& key:mappedKeys){if(key)art3m1s_runtime_feed_key(runtime,key,0);key=0;}
            art3m1s_runtime_feed_mouse_button(runtime,1,0);
            art3m1s_runtime_feed_mouse_button(runtime,2,0);
            for(unsigned i=0;i<7;i++)menuKeys[i]=art3m1s_runtime_host_action_key(runtime,menuActions[i]);
            fontMenuOpen=false;
            hostMenu=true;hostMenuItem=0;buttons=pad.buttons;touched=touch.reportNum>0;
            direct::log("[host-menu] fallback opened");return;
        }
#endif
        uint32_t changed=buttons^pad.buttons;if((previousKeys^currentKeys)&currentKeys&(SCE_CTRL_CROSS|SCE_CTRL_CIRCLE|SCE_CTRL_START))gxm_media_skip();
        // Low key codes also work with scripts that cap input at 226.
        // 225 uses the core's guarded alias to the script's native MENU binding.
        struct Key{uint32_t b,k;};const Key keys[]={
            {SCE_CTRL_CIRCLE|SCE_CTRL_START,13},{SCE_CTRL_CROSS,27},
            {SCE_CTRL_TRIANGLE|SCE_CTRL_UP,38},{SCE_CTRL_SQUARE,225},{SCE_CTRL_SELECT,113},
            {SCE_CTRL_RTRIGGER,17},{SCE_CTRL_LEFT,37},
            {SCE_CTRL_RIGHT,39},{SCE_CTRL_DOWN,40}};
        for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);++i){auto key=keys[i];
            bool down=(currentKeys&key.b)!=0,wasDown=(previousKeys&key.b)!=0;
            if(down==wasDown)continue;
#ifdef DIRECT_SEMANTIC_CONTROLS
            if(down){
                // Select is a semantic action; other keys retain UI navigation.
                if(key.b==(SCE_CTRL_TRIANGLE|SCE_CTRL_UP) && art3m1s_runtime_host_menu_context(runtime)) {
                    // Up may mean scene-back in the script; request the registered
                    // history action in dialogue and retain arrows in modal UI.
                    const auto history=art3m1s_runtime_host_action_key(runtime,2);
                    if(history)key.k=history;
                }
                if(key.b==SCE_CTRL_SELECT)key.k=art3m1s_runtime_host_menu_context(runtime)?art3m1s_runtime_host_action_key(runtime,1):0;
                if(key.b==SCE_CTRL_SQUARE)key.k=art3m1s_runtime_host_menu_context(runtime)&&art3m1s_runtime_has_native_host_menu(runtime)?art3m1s_runtime_host_action_key(runtime,0):0;
                mappedKeys[i]=key.k;
            }else{key.k=mappedKeys[i];mappedKeys[i]=0;}
#endif
            if(key.b==SCE_CTRL_RTRIGGER)direct::log("[controlskip-input] down=%d key=%u",int(down),unsigned(key.k));
            if(key.k)art3m1s_runtime_feed_key(runtime,key.k,down);
        }
        if(std::abs(int(pad.lx)-128)>24)mouseX+=(int(pad.lx)-128)/20;if(std::abs(int(pad.ly)-128)>24)mouseY+=(int(pad.ly)-128)/20;
        int w=art3m1s_runtime_stage_width(runtime),h=art3m1s_runtime_stage_height(runtime);
        mouseX=std::clamp(mouseX,0,std::max(w-1,0));mouseY=std::clamp(mouseY,0,std::max(h-1,0));
        bool gameTouch=touch.reportNum>0;
#ifdef DIRECT_SEMANTIC_CONTROLS
        // A menu tap belongs to the host until release, even after the menu closes.
        // Otherwise the same finger presses a control in the newly opened game UI.
        if(!gameTouch)menuTouchConsumed=false;
        gameTouch=gameTouch&&!menuTouchConsumed;
#endif
        if(gameTouch){
            gameTouch=direct::game_viewport(w,h).touch(touch.report[0].x,touch.report[0].y,w,h,mouseX,mouseY);
            if(gameTouch&&!touched)gxm_media_skip();
        }
        if(tracing&&(changed||touched!=(touch.reportNum>0)))
            direct::log("[input-trace] buttons=%08x touch=%u mouse=%d,%d",unsigned(pad.buttons),unsigned(touch.reportNum),mouseX,mouseY);
        art3m1s_runtime_feed_mouse(runtime,mouseX,mouseY);art3m1s_runtime_feed_mouse_button(runtime,1,gameTouch);
        art3m1s_runtime_feed_mouse_button(runtime,2,rightClick);
        buttons=pad.buttons;touched=touch.reportNum>0;
    }
    bool dialogInputCaptured=false;
    bool dialog_input(const SceCtrlData& pad,const SceTouchData& touch){
        const bool busy=script_dialog_busy();
        if(!busy&&!dialogInputCaptured)return false;
        if(!dialogInputCaptured){
#ifdef DIRECT_SEMANTIC_CONTROLS
            for(auto& key:mappedKeys){if(key)art3m1s_runtime_feed_key(runtime,key,0);key=0;}
            if(menuPulse){art3m1s_runtime_feed_key(runtime,menuPulse,0);menuPulse=0;}
#endif
            for(uint32_t key:{13u,27u,38u,225u,113u,17u,37u,39u,40u})art3m1s_runtime_feed_key(runtime,key,0);
            art3m1s_runtime_feed_mouse_button(runtime,1,0);art3m1s_runtime_feed_mouse_button(runtime,2,0);
        }
        dialogInputCaptured=true;buttons=pad.buttons;touched=touch.reportNum>0;
        rightClickStartConsumed=(pad.buttons&SCE_CTRL_START)!=0;
        // Keep the closing button/touch out of the resumed game until released.
        if(!busy&&!pad.buttons&&!touch.reportNum)dialogInputCaptured=false;
        last=sceKernelGetProcessTimeWide();return true;
    }
    void tick(const SceCtrlData& pad,const SceTouchData& touch){
        if(loading_issue_input(pad,touch))return;
        if(!error.empty()){if(pad.buttons&SCE_CTRL_CROSS)leaving=true;return;}
        if(phase==0){phase=1;if(pthread_create(&worker,nullptr,load,this))error="无法启动资源读取线程";else joining=true;return;}
        if(phase==1){if(result.load()!=-999){pthread_join(worker,nullptr);joining=false;if(result<0)error="无法打开游戏目录";else phase=2;}return;}
        if(phase==2){loading_stage(direct::LoadingProgress::Engine);phase=3;return;}
        if(phase==3){
            if(!resolutionChecked){
                resolutionChecked=true;
                auto bytes=read_ini(entry.path+"/system.ini");
                if(!bytes.empty()){
                    std::string ini(bytes.begin(),bytes.end());
                    const auto configured=direct::resolve_game_platform(platform_directory(entry));
                    selectedPlatform=configured.name;
                    if(std::strcmp(selectedPlatform,"AUTO")==0){
                        int status[6]={};
                        const auto save=std::string(art3m1s::kDataRoot)+"/saves/"+entry.id;
                        const int probe=host_files_probe_platform_resources(entry.path.c_str(),save.c_str(),status);
                        if(probe<0){error="无法检查启动平台资源，请手动选择启动方式。";return;}
                        const int choice=direct::choose_auto_platform(ini,status,[](const std::string& path){
                            return host_read(path.c_str(),nullptr,0,-1)>0;
                        },direct::load_auto_platform_tables_settings(fontSettingsDirectory,entry.id));
                        direct::log("[platform-auto] selected=%d status=%d,%d,%d,%d,%d,%d",choice,status[0],status[1],status[2],status[3],status[4],status[5]);
                        if(choice<0){error="未找到启动脚本和资源匹配的平台，请检查资源或手动选择启动方式。";return;}
                        selectedPlatform=direct::kGamePlatforms[choice];
                    }
                    const char* platform=selectedPlatform;
                    const bool autoTables=direct::load_auto_platform_tables_settings(fontSettingsDirectory,entry.id);
                    host_files_set_auto_platform_tables(autoTables);
                    if(autoTables)direct::add_platform_section(ini,platform);
                    if(direct::load_resolution_override(fontSettingsDirectory,entry.id,false))direct::override_ini_resolution(ini,platform);
                    const bool forceTable=direct::load_resolution_override(fontSettingsDirectory,entry.id,true);
                    host_files_set_table_resolution_override(platform,forceTable);
                    resolutionNotice.check(direct::platform_resolution(ini,platform));
                    host_files_prepare_platform_tables(platform,int(resolutionNotice.size.width),int(resolutionNotice.size.height));
                    std::string tableName="list_";for(const char* p=platform;*p;++p)tableName+=char(*p>='A'&&*p<='Z'?*p+32:*p);tableName+=".tbl";
                    const auto tablePath="system/table/"+tableName;
                    const int tableLength=host_read(tablePath.c_str(),nullptr,0,-1);
                    std::string table;
                    if(tableLength>0&&tableLength<=2*1024*1024){
                        table.resize(tableLength);
                        if(host_read(tablePath.c_str(),reinterpret_cast<uint8_t*>(table.data()),tableLength,0)!=tableLength)table.clear();
                    }
                    resolutionNotice.check_table(tableName,forceTable&&!table.empty()?"init={game_width=960,game_height=540}":table);
                    direct::log("[resolution-table-notice] table=%s width=%u height=%u known=%d",tableName.c_str(),resolutionNotice.tableSize.width,resolutionNotice.tableSize.height,int(resolutionNotice.tableSize.known()));
                    direct::log("[resolution-notice] platform=%s width=%u height=%u shown=%d",platform,resolutionNotice.size.width,resolutionNotice.size.height,int(resolutionNotice.open));
                }
                if(resolutionNotice.open)return;
            }
            if(resolutionNotice.open){
                const int action=resolutionNotice.input(pad.buttons,touch);
                if(action<0){leaving=true;return;}
                if(action==2){const int result=sceAppMgrLaunchAppByUri(0x20000,resolutionNotice.readme_url());
                    direct::log("[resolution-notice] readme-link result=%d",result);return;}
                if(action==0)return;
                resolutionNotice.open=false;
            }
            boot();buttons=pad.buttons;touched=touch.reportNum>0;return;
        }
        script_dialog_pump();
        if(dialog_input(pad,touch))return;
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu){host_menu_input(pad,touch);last=sceKernelGetProcessTimeWide();return;}
#endif
        uint64_t now=sceKernelGetProcessTimeWide();update_trace(now);
#ifdef DIRECT_SCENE_ORDER_CANDIDATE
        update_scene_order_cache(now);
#endif
#if defined(DIRECT_MESSAGE_CANDIDATE) || defined(DIRECT_MESSAGE_INPUT_CANDIDATE)
        update_message_cache(now);
#endif
#ifdef DIRECT_TEXT_EPOCH_CANDIDATE
        update_text_epoch(now);
#endif
#ifdef DIRECT_HISTORY_CANDIDATE
        update_history_cache(now);
#endif
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
        update_deferred_finish(now);
#endif
#ifdef DIRECT_TEXT_LAYOUT_CANDIDATE
        update_layout_cache(now);
#ifdef DIRECT_TEXT_COMMAND_CANDIDATE
        update_command_cache(now);
#ifdef DIRECT_KEYLESS_CANDIDATE
        update_keyless(now);
#endif
#endif
#endif
        uint32_t delta=std::clamp(uint32_t((now-last)/1000),1u,100u);last=now;
        if(loading.pending)loading_stage(direct::LoadingProgress::Script,true);
        if(art3m1s_runtime_advance_without_render(runtime,delta)<=0){error="启动脚本执行失败";return;}
        if(collect_loading_issue())return;
        benchmark_tick(sceKernelGetProcessTimeWide());
        runtimeAdvanced=true;
        uint64_t logicDone=tracing?sceKernelGetProcessTimeWide():0;
        if(loading.pending)loading_stage(direct::LoadingProgress::FirstFrame,true);
        if(!host_video_fullscreen_active()){
            if(art3m1s_runtime_prepare_gxm_textures(runtime)<0){error="首帧资源准备失败";return;}
#ifdef DIRECT_RECOVERED_PACKET
            if(art3m1s_recovery_prepare_resources()<0){error="Recovered texture preparation failed";return;}
#endif
        }
        // Preserve the previous host's ordering: consume last frame's input in
        // advance, then collect input for the next frame before presenting.
        if(collect_loading_issue())return;
        if(!dialog_input(pad,touch))input(pad,touch);
        if(tracing){uint64_t done=sceKernelGetProcessTimeWide();logicMax=std::max(logicMax,logicDone-now);prepareMax=std::max(prepareMax,done-logicDone);
            if(done-now>16667)++slowTicks;
            if(done-traceAt>=5000000){direct::log("[nextline-trace] logic_max_us=%llu prepare_input_max_us=%llu tick_over16ms=%u",(unsigned long long)logicMax,(unsigned long long)prepareMax,slowTicks);
                static uint8_t snapshot[32768];int n=art3m1s_runtime_profiler_snapshot(runtime,snapshot,sizeof(snapshot)-1);
                if(n>0&&n<int(sizeof(snapshot))){snapshot[n]=0;direct::log("[nextline-core] %s",snapshot);}
                traceAt=sceKernelGetProcessTimeWide();logicMax=prepareMax=slowTicks=0;}}
        if(art3m1s_runtime_is_exit_requested(runtime))leaving=true;
    }
    uint64_t particleClockNext=0;bool particleClockActive=false;
    bool particle_active(){
        if(!runtime||phase!=4||!error.empty()||leaving
#ifdef DIRECT_SEMANTIC_CONTROLS
            ||hostMenu
#endif
        ){particleClockNext=0;particleClockActive=false;return false;}
        const auto now=sceKernelGetProcessTimeWide();
        if(now>=particleClockNext){
            particleClockActive=art3m1s_runtime_particle_active(runtime)!=0;
            particleClockNext=now+250000;
        }
        return particleClockActive;
    }
    bool image_mask_active()const{
        if(!runtime||phase!=4||!error.empty()||leaving)return false;
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu)return false;
#endif
        return art3m1s_runtime_image_mask_active(runtime)!=0;
    }
    bool emote_active()const{
        if(!runtime||phase!=4||!error.empty()||leaving)return false;
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu)return false;
#endif
        return art3m1s_runtime_emote_active(runtime)!=0;
    }
    bool effect_pan_active()const{
        if(!runtime||phase!=4||!error.empty()||leaving)return false;
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu)return false;
#endif
        return art3m1s_runtime_effect_pan_active(runtime)!=0;
    }
    void prepare(){
        if(loadingIssue){prepare_loading_issue();return;}
        if(resolutionNotice.open){resolutionNotice.prepare();return;}
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu){if(!direct::fallback_menu_prepare()){
            direct::log("[host-menu] atlas unavailable; closing fallback menu");close_host_menu();}return;}
#endif
        if(!loading.pending&&error.empty())return;
        prepare_loading();direct::ui_prepare("× 返回",24);direct::ui_prepare(error.c_str(),24);}
    void draw(){
        gameFrameDrawn=false;
        if(loadingIssue){draw_loading_issue();return;}
        if(resolutionNotice.open){resolutionNotice.draw();return;}
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(hostMenu&&fontMenuOpen){fontMenu.draw();return;}
        if(hostMenu){direct::rect(0,0,960,544,0x101b2bff);direct::fallback_menu_text(240,57,direct::FallbackLabel::Title);
            for(int i=0;i<14;i++){float y=85+i*28;direct::rect(240,y,480,26,i==hostMenuItem?0x286482ff:0x1c2838ff);
                direct::fallback_menu_text(260,y+24,i==7?direct::FallbackLabel::FontEntry:i==8?direct::FallbackLabel::HideToolbar:i==9?direct::FallbackLabel::HideVolumeBar:i==10?direct::FallbackLabel::PerformanceHud:i==11?direct::FallbackLabel::CacheHud:i==12?direct::FallbackLabel::Return:i==13?direct::FallbackLabel::ExitGame:direct::FallbackLabel(unsigned(direct::FallbackLabel::Save)+i),i>=7||menuKeys[i]?0xffffffff:0x8895a5ff);
                if(i>=8&&i<=11)direct::fallback_menu_text(660,y+24,(i==8?toolbarHidden:i==9?volumeBarHidden:i==10?direct::performanceHudEnabled:direct::cacheHudEnabled)?direct::FallbackLabel::FontOn:direct::FallbackLabel::FontOff);}
            if(toolbarSaveFailed)direct::fallback_menu_text(240,491,direct::FallbackLabel::FontError,0xff8080ff);
            direct::fallback_menu_text(240,520,direct::FallbackLabel::Help);return;}
#endif
        if(phase==4&&runtimeAdvanced&&error.empty()){
            int rendered=1;
            if(host_video_fullscreen_active())art3m1s_gxm_frame_begin(art3m1s_runtime_stage_width(runtime),art3m1s_runtime_stage_height(runtime));
            else rendered=art3m1s_runtime_present_gxm(runtime);
            host_video_present_idle();
            if(rendered<0){error="游戏画面绘制失败";return;}
            // A failure discovered during submission is presented next frame,
            // after its text has been prepared outside the active GXM scene.
            if(loading.pending&&loadingDiagnostics.snapshot()){draw_loading();return;}
            gameFrameDrawn=loading.observe_frame(rendered,art3m1s_gxm_frame_has_content()!=0);
            if(loading.pending&&!gameFrameDrawn)draw_loading();
            else if(!direct::fit_game_frame(art3m1s_runtime_stage_width(runtime),art3m1s_runtime_stage_height(runtime)))error="游戏画面比例调整失败";
            return;
        }
        if(error.empty()){draw_loading();return;}
        direct::ui_text(48,110,24,error.c_str());direct::menu_text(48,170,22,entry.title.c_str());
        if(!error.empty()){direct::ui_text(48,250,24,"× 返回");return;}
    }
};
}
namespace direct { void log(const char* format,...){
    if(!logActive)return;
    va_list args;va_start(args,format);logQueue.append(format,args);va_end(args);
} }
extern "C" void host_load_timing_log(const char* op,const char* path,uint64_t wait,uint64_t work,uint64_t ended,int result){
    direct::log("[load-block] op=%s path=%.180s tid=%d wait_us=%llu work_us=%llu at_us=%llu result=%d; nested stages overlap",
        op,path?path:"",sceKernelGetThreadId(),(unsigned long long)wait,(unsigned long long)work,(unsigned long long)ended,result);
}
extern "C" void host_loading_show(int stage,const char* detail){int done=0,total=0;if(stage==2&&detail&&std::sscanf(detail,"PFS %d / %d",&done,&total)==2){archiveTotal=total;archiveDone=std::max(done-1,0);}}
extern "C" void host_loading_finish(){}
extern "C" void art3m1s_gxm_shader_progress(unsigned done,unsigned total,const char* file,int stage){
    if(direct::shaderProgressCallback)direct::shaderProgressCallback(direct::shaderProgressContext,done,total,file,direct::ShaderStage(stage));
}
extern "C" void art3m1s_gxm_shader_stage(int stage){direct::shader_stage(direct::ShaderStage(stage));}
extern "C" void host_clock_video_active(int active){
    bool changed=cpuClock.video_active(active!=0);
    changed=es4Clock.video_active(active!=0)||changed;
    if(changed)report_cpu_clock(active?"ogv-start":"ogv-stop");
}

int main(){
    sceIoMkdir(art3m1s::kDataRoot,0777);sceIoMkdir(art3m1s::kGamesRoot,0777);
    bool logEnabled=true;bool logReadable=direct::load_log_settings(logSettingsPath,logEnabled);logActive=logEnabled;
    if(logActive){
        sceIoRemove("ux0:data/art3m1s-gxm/host.previous.log");sceIoRename("ux0:data/art3m1s-gxm/host.log","ux0:data/art3m1s-gxm/host.previous.log");
        output=std::fopen("ux0:data/art3m1s-gxm/host.log","w");if(output)std::setvbuf(output,nullptr,_IOFBF,32768);
    }
    if(!logQueue.start(log_sink,[]()->uint64_t{return sceKernelGetProcessTimeWide();},
        [](){sceKernelChangeThreadPriority(0,180);})){if(output){std::fputs("log worker failed to start; exiting diagnostic build\n",output);std::fclose(output);output=nullptr;}return 1;}
    direct::log("[log-async] enabled slots=32 line_bytes=16384 priority=180; hot-animation LRU plus completed async surface lifecycle");
    direct::log("[dmr] status=%s grow_result=0x%08x free_before=%d free_after=%d heap_mib=%u",
                dmr_startup.status, static_cast<unsigned>(dmr_startup.grow_result),
                dmr_startup.free_before, dmr_startup.free_after, _newlib_heap_size_user / (1024 * 1024));
#if defined(DIRECT_BUILTIN_EFFECTS)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " builtin-v4 build %s %s; retained opaque group result; original sprite shader bytes preserved; effect invalidation and offscreen fences",__DATE__,__TIME__);
#elif defined(DIRECT_TEXT_EPOCH_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-text-epoch build %s %s; renderer-owned backlog/metrics mutation cache; GPU unchanged",__DATE__,__TIME__);
#elif defined(DIRECT_REBUILD_AUDIT_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-rebuild-audit build %s %s; message-input core with rebuild reason counters; GPU unchanged",__DATE__,__TIME__);
#elif defined(DIRECT_MESSAGE_INPUT_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-message-input build %s %s; isolated exact message cache; full-cover GPU unchanged",__DATE__,__TIME__);
#elif defined(DIRECT_FULL_COVER_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-full-cover build %s %s; visible-clip plus pending opaque cover culling; unchanged core, shaders, waits",__DATE__,__TIME__);
#elif defined(DIRECT_VISIBLE_CLIP_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-visible-clip build %s %s; history core unchanged; target-visible clip redundancy only; unchanged shaders and GPU waits",__DATE__,__TIME__);
#ifdef DIRECT_DRAW_AUDIT
    direct::log("DRAW AUDIT: emulator geometry diagnostics; not hardware performance candidate");
#endif
#elif defined(DIRECT_REUSE_HISTORY_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-reuse-history build %s %s; optL-reuse plus immutable history cache; unchanged shaders and GPU waits",__DATE__,__TIME__);
#elif defined(DIRECT_DRAWLIST_REUSE_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL-reuse candidate build %s %s; optL core plus CPU DrawList buffer reuse; unchanged shaders and GPU waits; hardware OOM mitigation under validation",__DATE__,__TIME__);
#elif defined(DIRECT_NUMERIC_TWEEN_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optR numeric tween build %s %s; REBUILT current core, not pinned Opt2; optQ CPU plus numeric tween/reveal iteration, optK GPU/end waits and unchanged shaders",__DATE__,__TIME__);
#elif defined(DIRECT_SCENE_ORDER_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optQ scene order cache build %s %s; REBUILT current core, not pinned Opt2; optP CPU, optK GPU/end waits and unchanged shaders; live cached/uncached traversal gate",__DATE__,__TIME__);
#elif defined(DIRECT_REBUILD_PROFILE_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optP rebuild diagnostics build %s %s; REBUILT current core, not pinned Opt2; optO CPU, optK GPU/end waits and unchanged shaders; diagnostic only",__DATE__,__TIME__);
#elif defined(DIRECT_MESSAGE_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optO message cache build %s %s; REBUILT current core, not pinned Opt2; optN timing, optK GPU/end waits and unchanged shaders; exact ordered/hash-map comparison gate",__DATE__,__TIME__);
#elif defined(DIRECT_TEXT_SYNC_PROFILE_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optN text sync timings build %s %s; REBUILT current core, not pinned Opt2; optM history, optK GPU/end waits and unchanged shaders; diagnostic only",__DATE__,__TIME__);
#elif defined(DIRECT_HISTORY_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optM history cache build %s %s; REBUILT current core, not pinned Opt2; optK GPU/end waits and unchanged shaders, live immutable-history/deep-compare gate",__DATE__,__TIME__);
#elif defined(DIRECT_DEFERRED_FINISH_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optL guarded waits build %s %s; optK core archive (rebuilt, not pinned Opt2), optG audio; shaders unchanged; live end/begin wait comparison",__DATE__,__TIME__);
#elif defined(DIRECT_KEYLESS_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optK keyless candidate build %s %s; REBUILT current core, not pinned Opt2; optJ text commands, optG audio and unchanged host GPU/shaders",__DATE__,__TIME__);
#elif defined(DIRECT_TEXT_COMMAND_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optJ command cache candidate build %s %s; REBUILT current core, not pinned Opt2; optG audio, optE renderer and unchanged host shaders",__DATE__,__TIME__);
#elif defined(DIRECT_TEXT_LAYOUT_CANDIDATE)
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optI layout cache candidate build %s %s; REBUILT current core, not pinned Opt2; optG audio, optE renderer and unchanged host shaders",__DATE__,__TIME__);
#else
    direct::log("Art3m1sPSV " DIRECT_APP_VERSION " optH profile gate build %s %s; optG audio and optE renderer, live diagnostic profiling control; pinned Opt2 core and unchanged shaders",__DATE__,__TIME__);
#endif
    flush_log();
    av_log_set_callback(media_log);av_log_set_level(AV_LOG_INFO);
    direct::ClockSettings clockSettings;
    const bool clockSettingsRead=direct::load_clock_settings(clockSettingsPath,clockSettings);
    configure_clocks(clockSettings);report_cpu_clock(clockSettingsRead?"startup":"config-read-failed");
#ifdef ART3M1S_HOST_CPU3
    host_cpu_affinity_init();
    art3m1s_register_worker_init_callback(host_background_thread_enter);
#endif
    SceAppUtilInitParam init{};SceAppUtilBootParam boot{};sceAppUtilInit(&init,&boot);
    shellEventsResult=sceShellUtilInitEvents(0);report_loading_ps("init",shellEventsResult);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT,SCE_TOUCH_SAMPLING_STATE_START);
#ifdef DIRECT_RESOURCE_LEDGER
    art3m1s_register_log_callback(core_log);
    direct::log("[resource-ledger] A1 observation version=%u owners=11; reserve is accounting only, no admission or eviction policy",art3m1s_resource_ledger_audio_version());
#endif
    if(!direct::init()){cpuClock.shutdown();es4Clock.shutdown();logQueue.stop();if(output){std::fclose(output);output=nullptr;}return 1;}
    const std::string debugSettingsPath="ux0:data/art3m1s-gxm/debug-settings.txt";
    bool debugEnabled=false;bool debugReadable=direct::load_debug_settings(debugSettingsPath,debugEnabled);
    const std::string rgbaMaskSettingsPath="ux0:data/art3m1s-gxm/vulkan-rgba-mask.txt";
    bool rgbaMaskCompatibility=false;
    bool rgbaMaskReadable=direct::load_debug_settings(rgbaMaskSettingsPath,rgbaMaskCompatibility);
    direct::log("[debug-setting] enabled=%d readable=%d startup_self_test=%d",int(debugEnabled),int(debugReadable),int(debugEnabled));
    direct::log("[vulkan-rgba-mask] enabled=%d readable=%d",int(rgbaMaskCompatibility),int(rgbaMaskReadable));
    const auto validationStarted=sceKernelGetProcessTimeWide();
    bool retainedReady=false;
    // Debug owns the entire probe path, including one-shot performance studies.
    // Normal boots must not hide 30 seconds of validation behind a black screen,
    // nor leave the shipped render optimizations disabled by skipping their tests.
    if(debugEnabled){
        sceIoRemove("ux0:data/art3m1s-gxm/retained-probe.once"); // Legacy Debug request.
        retainedReady=direct::retained_self_test(rgbaMaskCompatibility);
        SceIoStat externalProbeStat{};
        if(sceIoGetstat("ux0:data/art3m1s-gxm/texture-fragment-probe.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/texture-fragment-probe.once");
            direct::log("[atlas-fragment-validation] pass=%d",int(direct::texture_fragment_self_test()));
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/filter-chain-probe.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/filter-chain-probe.once");
            direct::log("[filter-chain-validation] pass=%d",int(direct::filter_chain_self_test()));
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/screen-blend-probe.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/screen-blend-probe.once");
            direct::screen_blend_self_test();
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/external-shader-probe.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/external-shader-probe.once");
            direct::log("[external-validation] pass=%d",int(direct::external_shader_self_test()));
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/bundled-shader-probe.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/bundled-shader-probe.once");
            direct::log("[bundled-validation-result] pass=%d",int(direct::bundled_shader_self_test()));
        }
        direct::shared_surface_self_test();
        direct::luma_texture_self_test();
        direct::alpha_texture_self_test();
        direct::startup_validation_display(true);
        if(sceIoGetstat("ux0:data/art3m1s-gxm/cache-study-threads.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/cache-study-threads.once");
            direct::cache_compression_study(std::string(art3m1s::kGamesRoot)+"/TEST_CPU_CACHE_THREADS",true);
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/cache-study-coverage.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/cache-study-coverage.once");
            direct::cache_compression_study(std::string(art3m1s::kGamesRoot)+"/TEST_CPU_CACHE_COVERAGE",true);
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/cache-study.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/cache-study.once");
            direct::cache_compression_study(std::string(art3m1s::kGamesRoot)+"/TEST_CPU_CACHE",true);
        }
        if(sceIoGetstat("ux0:data/art3m1s-gxm/texture-study.once",&externalProbeStat)>=0){
            sceIoRemove("ux0:data/art3m1s-gxm/texture-study.once");
            for(const char* id:{"TEST_TEXTURE_A","TEST_TEXTURE_B","TEST_TEXTURE_C"})
                direct::texture_study_demo(std::string(art3m1s::kGamesRoot)+"/"+id,true);
        }
    }else retainedReady=direct::initialize_release_render_paths(rgbaMaskCompatibility);
    SceIoStat viewportProbe{};
    if(sceIoGetstat("ux0:data/art3m1s-gxm/viewport-probe.once",&viewportProbe)>=0){
        sceIoRemove("ux0:data/art3m1s-gxm/viewport-probe.once");
        direct::log("[viewport-validation] pass=%d",int(direct::game_viewport_self_test()));
    }
    direct::log("[render-capabilities] startup_validation=%d mode=%s retained=%d local_base=%d overlay=%d elapsed_us=%llu",
        int(debugEnabled),debugEnabled?"debug":"release",int(retainedReady),int(direct::local_base_enabled()),int(direct::overlay_cache_enabled()),
        (unsigned long long)(sceKernelGetProcessTimeWide()-validationStarted));
    direct::log("[clock-readonly] arm=%d bus=%d gpu=%d xbar=%d MHz",
        scePowerGetArmClockFrequency(),scePowerGetBusClockFrequency(),scePowerGetGpuClockFrequency(),scePowerGetGpuXbarClockFrequency());
    const std::string languagePath="ux0:data/art3m1s-gxm/ui-language.txt";
    bool languageConfigured=false;
    direct::load_ui_language(languagePath,&languageConfigured);
    bool languageOpen=!languageConfigured;direct::LanguageMenu languageMenu;
    std::vector<art3m1s::GameEntry> games;size_t selected=0;
    auto restoreSelection=art3m1s::load_last_game();
    bool firstLibraryScan=true,resourceNoticeOpen=false;direct::ResourceNotice resourceNotice;
    direct::Cpu3Setting cpu3Setting;cpu3Setting.open();
    bool launcherFontOpen=false;direct::FontSettingsMenu launcherFontMenu;
    bool launcherImageCacheOpen=false;direct::ImageCacheMenu launcherImageCacheMenu;
    bool launcherPsbOpen=false;direct::PsbCacheMenu launcherPsbMenu;
    bool launcherOgvOpen=false;direct::OgvCacheMenu launcherOgvMenu;
    bool launcherGameOpen=false;direct::GameSettingsMenu launcherGameMenu;
    bool launcherImageCompressionOpen=false;direct::ImageCompressionMenu launcherImageCompressionMenu;
    bool launcherLargeImageOpen=false;direct::LargeImageMenu launcherLargeImageMenu;
    bool launcherCpuCacheOpen=false;direct::CpuCacheMenu launcherCpuCacheMenu;
    bool launcherClockOpen=false;direct::ClockSettingsMenu launcherClockMenu;
    bool launcherSettingsOpen=false;direct::LauncherSettingsMenu launcherSettingsMenu;
    bool launcherAboutOpen=false;direct::LauncherAbout launcherAbout;direct::LauncherLibrary launcherIcons;
    direct::LauncherCatalog launcherCatalog;
    const std::string shaderSettingsPath="ux0:data/art3m1s-gxm/shader-settings.txt";
    direct::ShaderSettings shaderSettings;bool shaderReadable=direct::load_shader_settings(shaderSettingsPath,shaderSettings);
    direct::external_shader_options(shaderSettings);
    const std::string cacheHudPath=direct::cacheHudPath;
    direct::load_cache_hud_setting();
    bool& cacheHudEnabled=direct::cacheHudEnabled;bool& cacheHudReadable=direct::cacheHudReadable;direct::CacheHud cacheHud;
    direct::load_performance_hud();direct::PerformanceHud performanceHud;
    std::unique_ptr<Game> game;uint32_t previous=0;bool previousTouch=false;uint64_t heartbeat=0;bool startupPresented=false;
    const auto libraryVisible=[&]{
        return !languageOpen&&!resourceNoticeOpen&&!game&&!launcherAboutOpen&&!launcherClockOpen
            &&!launcherSettingsOpen&&!launcherFontOpen&&!launcherImageCompressionOpen&&!launcherLargeImageOpen
            &&!launcherCpuCacheOpen&&!launcherImageCacheOpen&&!launcherPsbOpen&&!launcherOgvOpen&&!launcherGameOpen;
    };
    direct::UpdateCheck updateCheck(DIRECT_APP_VERSION);bool updateReported=false;
    uint64_t mediaUs=0,logicUs=0,presentUs=0,captureUs=0,maxUs=0,clockUs=0,postUs=0;unsigned samples=0,slowFrames=0;

    const char* externalDemoHelp="外置演示首次需在 START 设置开启 Shader 转换、编译";
    for(;;){
        const uint64_t t0=sceKernelGetProcessTimeWide();
        direct::performance_frame_begin(direct::performanceHudEnabled&&game!=nullptr);
        SceCtrlData pad{};SceTouchData touch{};sceCtrlPeekBufferPositive(0,&pad,1);sceTouchPeek(SCE_TOUCH_PORT_FRONT,&touch,1);
        uint32_t pressed=pad.buttons&~previous;bool touchEdge=touch.reportNum&&!previousTouch;
        previous=pad.buttons;previousTouch=touch.reportNum>0;gxm_media_pump();
        bool rSkip=game&&game->phase==4&&game->error.empty()&&!game->loading.pending&&(pad.buttons&SCE_CTRL_RTRIGGER);
#ifdef DIRECT_SEMANTIC_CONTROLS
        rSkip=rSkip&&game&&!game->hostMenu;
#endif
        cpuClock.skip_active(rSkip);es4Clock.skip_active(rSkip);
        const uint64_t t1=sceKernelGetProcessTimeWide();
        bool rebuildLauncherGlyphs=false;
        if(libraryVisible()&&launcherCatalog.poll(t0)){
            rebuildLauncherGlyphs=launcherCatalog.reindexed();
            const std::string keep=games.empty()?restoreSelection:games[selected].id;
            games=launcherCatalog.games();
            selected=0;
            direct::sort_library(games,selected,launcherIcons.descending);
            for(size_t i=0;i<games.size();++i)if(games[i].id==keep){selected=i;break;}
            launcherIcons.clear_page();
            if(firstLibraryScan){
                firstLibraryScan=false;
                resourceNoticeOpen=direct::ResourceNotice::needed(games);
            }
        }
        if(!libraryVisible()||games.empty())launcherIcons.reset_navigation();
        if(languageOpen&&(pressed&SCE_CTRL_CROSS))break;
        if(languageOpen){
            if(languageMenu.input(pressed,touchEdge,touch)){
                languageMenu.failed=!direct::save_ui_language(languagePath,languageMenu.selected());
                if(!languageMenu.failed){languageOpen=false;direct::menu_release();}
            }
        }
        else if(resourceNoticeOpen){
            const bool confirmTap=touchEdge&&touch.reportNum&&touch.report[0].x/2>=320&&touch.report[0].x/2<640&&touch.report[0].y/2>=452&&touch.report[0].y/2<504;
            if(resourceNotice.tool_tapped(touchEdge,touch)){
                const int result=sceAppMgrLaunchAppByUri(0x20000,direct::ResourceNotice::toolUrl);
                direct::log("[resource-notice] porttool-link result=%d",result);
            }else if(resourceNotice.readme_tapped(touchEdge,touch)){
                const int result=sceAppMgrLaunchAppByUri(0x20000,resourceNotice.readme_url());
                direct::log("[resource-notice] github-link result=%d",result);
            }else if((pressed&SCE_CTRL_CIRCLE)||confirmTap){if(resourceNotice.acknowledge())resourceNoticeOpen=false;}
        }
        else if(game){game->tick(pad,touch);if(game->leaving)game.reset();}
        else if(launcherAboutOpen){const int action=launcherAbout.input(pressed,touchEdge,touch);
            if(action==1)launcherAboutOpen=false;
            else if(action==2){const int result=sceAppMgrLaunchAppByUri(0x20000,direct::LauncherAbout::githubUrl);
                direct::log("[launcher-about] github-link result=%d",result);}}
        else if(launcherClockOpen){
            const int action=launcherClockMenu.input(pressed,touchEdge,touch);
            if(action>0){launcherClockMenu.failed=!direct::save_clock_settings(clockSettingsPath,launcherClockMenu.value);
                if(!launcherClockMenu.failed){configure_clocks(launcherClockMenu.value);report_cpu_clock("menu-save");launcherClockMenu.saved=true;}}
            if(action<0)launcherClockOpen=false;
        }
        else if(launcherSettingsOpen){
            const int action=launcherSettingsMenu.input(pressed,touchEdge,touch);
            if(action<0)launcherSettingsOpen=false;
            else if(action==direct::LauncherSettingsMenu::dmrAction){
                auto& requested=launcherSettingsMenu.dmrRequested;
                if(requested<0)requested=dmr_read_setting();
                else {
                    const int next=requested==0;
                    launcherSettingsMenu.dmrFailed=dmr_save_setting(next)<0;
                    if(!launcherSettingsMenu.dmrFailed)requested=next;
                    direct::log("[dmr-setting] enabled=%d saved=%d takes_effect=restart",requested,int(!launcherSettingsMenu.dmrFailed));
                }
            }
            else if(action==9){launcherSettingsMenu.performanceFailed=!direct::toggle_performance_hud();}
            else if(action==10){
                launcherSettingsMenu.rgbaMaskFailed=!direct::save_debug_settings(rgbaMaskSettingsPath,!rgbaMaskCompatibility);
                if(!launcherSettingsMenu.rgbaMaskFailed){
                    rgbaMaskCompatibility=!rgbaMaskCompatibility;
                    rgbaMaskReadable=true;
                }
                direct::log("[vulkan-rgba-mask] enabled=%d saved=%d takes_effect=restart",int(rgbaMaskCompatibility),int(!launcherSettingsMenu.rgbaMaskFailed));
            }
            else if(action==8){
                const auto next=direct::uiLanguage==direct::UiLanguage::English?direct::UiLanguage::Chinese:direct::UiLanguage::English;
                launcherSettingsMenu.languageFailed=!direct::save_ui_language(languagePath,next);
                if(!launcherSettingsMenu.languageFailed){direct::menu_release();direct::fallback_menu_release();}
            }
            else if(action==1)cpu3Setting.toggle();
            else if(action==2){launcherClockMenu={current_clock_settings()};
                cpuClock.actual=scePowerGetArmClockFrequency();es4Clock.actual=scePowerGetGpuClockFrequency();launcherClockOpen=true;}
            else if(action==6){launcherSettingsMenu.debugFailed=!direct::save_debug_settings(debugSettingsPath,!debugEnabled);
                if(!launcherSettingsMenu.debugFailed){debugEnabled=!debugEnabled;debugReadable=true;launcherSettingsMenu.debugReadable=true;}
                direct::log("[debug-setting] enabled=%d saved=%d takes_effect=restart",int(debugEnabled),int(!launcherSettingsMenu.debugFailed));}
            else if(action==7){launcherSettingsMenu.logFailed=!direct::save_log_settings(logSettingsPath,!logEnabled);
                if(!launcherSettingsMenu.logFailed){logEnabled=!logEnabled;logReadable=true;launcherSettingsMenu.logReadable=true;}
                direct::log("[log-setting] enabled=%d saved=%d takes_effect=restart",int(logEnabled),int(!launcherSettingsMenu.logFailed));}
            else if(action==5){launcherSettingsMenu.cacheFailed=!direct::save_cache_hud(cacheHudPath,!cacheHudEnabled);
                if(!launcherSettingsMenu.cacheFailed){cacheHudEnabled=!cacheHudEnabled;cacheHudReadable=true;launcherSettingsMenu.cacheReadable=true;}
                direct::log("[cache-hud-setting] enabled=%d saved=%d",int(cacheHudEnabled),int(!launcherSettingsMenu.cacheFailed));}
            else if(action==3||action==4){auto next=shaderSettings;
                if(action==3)next.convert=!next.convert;else next.compile=!next.compile;
                launcherSettingsMenu.shaderFailed=!direct::save_shader_settings(shaderSettingsPath,next);
                if(!launcherSettingsMenu.shaderFailed){shaderSettings=next;shaderReadable=true;launcherSettingsMenu.shaderReadable=true;direct::external_shader_options(next);}}
        }
        else if(launcherFontOpen){
            int action=launcherFontMenu.input(pressed,touchEdge,touch);
            if(action>0){sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                if(!direct::save_font_settings(direct::font_settings_path(fontSettingsDirectory,games[selected].id),launcherFontMenu.value)){
                    launcherFontMenu.failed=true;action=0;}}
            if(action){launcherFontOpen=false;direct::fallback_menu_release();}
        }
        else if(launcherLargeImageOpen){
            int action=launcherLargeImageMenu.input(pressed,touchEdge,touch);
            if(action==1){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const auto& id=games[selected].id;
                auto& menu=launcherLargeImageMenu;
                menu.failed=!direct::save_large_image_scope(direct::large_image_scope_path(fontSettingsDirectory,id),menu.scope)
                    ||!direct::save_large_image_threshold_settings(fontSettingsDirectory,id,menu.threshold)
                    ||!direct::save_large_image_settings(fontSettingsDirectory,id,menu.enabled);
                if(menu.failed)action=0;else{launcherGameMenu.largeImageCompression=menu.enabled;launcherGameMenu.largeImageThreshold=menu.threshold;}
            }
            if(action)launcherLargeImageOpen=false;
        }
        else if(launcherCpuCacheOpen){
            int action=launcherCpuCacheMenu.input(pressed,touchEdge,touch);
            if(action>0){sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                launcherCpuCacheMenu.failed=!direct::save_cpu_cache_settings(direct::cpu_cache_settings_path(fontSettingsDirectory,games[selected].id),launcherCpuCacheMenu.value);
                if(launcherCpuCacheMenu.failed)action=0;
                direct::log("[cpu-image-cache-save] enabled=%d saved=%d",int(launcherCpuCacheMenu.value.enabled),int(!launcherCpuCacheMenu.failed));}
            if(action)launcherCpuCacheOpen=false;
        }
        else if(launcherImageCacheOpen){
            int action=launcherImageCacheMenu.input(pressed,touchEdge,touch);
            if(action>0&&selected<games.size()){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                launcherImageCacheMenu.failed=!direct::save_image_cache_settings(direct::image_cache_settings_path(fontSettingsDirectory,games[selected].id),launcherImageCacheMenu.value);
                if(launcherImageCacheMenu.failed)action=0;}
            if(action)launcherImageCacheOpen=false;
        }
        else if(launcherPsbOpen){
            int action=launcherPsbMenu.input(pressed,touchEdge,touch);
            if(action>0){sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                launcherPsbMenu.failed=!direct::save_psb_cache_settings(direct::psb_cache_settings_path(fontSettingsDirectory,games[selected].id),launcherPsbMenu.value);
                if(launcherPsbMenu.failed)action=0;}
            if(action)launcherPsbOpen=false;
        }
        else if(launcherOgvOpen){
            int action=launcherOgvMenu.input(pressed,touchEdge,touch);
            if(action>0){sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                launcherOgvMenu.failed=!direct::save_ogv_cache_settings(direct::ogv_cache_settings_path(fontSettingsDirectory,games[selected].id),launcherOgvMenu.value);
                if(launcherOgvMenu.failed)action=0;}
            if(action)launcherOgvOpen=false;
        }
        else if(launcherImageCompressionOpen){
            const int action=launcherImageCompressionMenu.input(pressed,touchEdge,touch);
            if(action<0)launcherImageCompressionOpen=false;
            else if(action==1){
                launcherLargeImageMenu={};const auto& id=games[selected].id;
                launcherLargeImageMenu.enabled=direct::load_large_image_settings(fontSettingsDirectory,id);
                launcherLargeImageMenu.threshold=direct::load_large_image_threshold_settings(fontSettingsDirectory,id);
                launcherLargeImageMenu.scope=direct::load_large_image_scope(direct::large_image_scope_path(fontSettingsDirectory,id));
                launcherLargeImageOpen=true;
            }else if(action==2){launcherCpuCacheMenu={};launcherCpuCacheMenu.value=direct::load_cpu_cache_settings(direct::cpu_cache_settings_path(fontSettingsDirectory,games[selected].id));launcherCpuCacheOpen=true;}
        }
        else if(launcherGameOpen){
            const int action=launcherGameMenu.input(pressed,touchEdge,touch);
            if(action<0)launcherGameOpen=false;
            else if(action==1){launcherFontMenu={direct::load_font_settings(direct::font_settings_path(fontSettingsDirectory,games[selected].id))};launcherFontOpen=true;}
            else if(action==17){launcherImageCacheMenu={};launcherImageCacheMenu.value=direct::load_image_cache_settings(direct::image_cache_settings_path(fontSettingsDirectory,games[selected].id));launcherImageCacheOpen=true;}
            else if(action==12){launcherPsbMenu={};launcherPsbMenu.value=direct::load_psb_cache_settings(direct::psb_cache_settings_path(fontSettingsDirectory,games[selected].id));launcherPsbOpen=true;}
            else if(action==9){launcherOgvMenu={};launcherOgvMenu.value=direct::load_ogv_cache_settings(direct::ogv_cache_settings_path(fontSettingsDirectory,games[selected].id));launcherOgvOpen=true;}
            else if(action==8){launcherImageCompressionMenu={};launcherImageCompressionOpen=true;}
            else if(action==2||action==6){
                const unsigned next=direct::step_game_platform(launcherGameMenu.platform,action==6);
                launcherGameMenu.failed=!direct::save_game_platform(platform_directory(games[selected],true),next);
                if(!launcherGameMenu.failed){launcherGameMenu.platform=next;
                    direct::log("[game-platform-save] id=%s platform=%s",games[selected].id.c_str(),direct::kGamePlatforms[next]);}
            }
            else if(action==4||action==5){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                if(direct::effective_emote_backend(launcherGameMenu.emoteBackend)==2){
                    const unsigned next=direct::step_emote_grid(launcherGameMenu.emoteGrid,action==5);
                    launcherGameMenu.failed=!direct::save_emote_grid_settings(fontSettingsDirectory,games[selected].id,next);
                    if(!launcherGameMenu.failed)launcherGameMenu.emoteGrid=next;
                    direct::log("[game-emote-grid-save] steps=%u saved=%d",next,int(!launcherGameMenu.failed));
                }else{
                    const unsigned next=direct::step_emote_mesh(launcherGameMenu.emoteMesh,action==5);
                    launcherGameMenu.failed=!direct::save_emote_mesh_settings(fontSettingsDirectory,games[selected].id,next);
                    if(!launcherGameMenu.failed)launcherGameMenu.emoteMesh=next;
                    direct::log("[game-emote-mesh-save] ratio=%.2f saved=%d",next/100.0f,int(!launcherGameMenu.failed));
                }
            }
            else if(action==11){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const unsigned next=launcherGameMenu.emoteBackend==2?0:2;
                launcherGameMenu.failed=!direct::save_emote_backend_settings(fontSettingsDirectory,games[selected].id,next);
                if(!launcherGameMenu.failed)launcherGameMenu.emoteBackend=next;
                direct::log("[game-emote-backend-save] backend=%u saved=%d",next,int(!launcherGameMenu.failed));
            }
            else if(action==10){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const bool next=!launcherGameMenu.audioFade;
                launcherGameMenu.failed=!direct::save_audio_fade_settings(fontSettingsDirectory,games[selected].id,next);
                if(!launcherGameMenu.failed)launcherGameMenu.audioFade=next;
                direct::log("[game-audio-fade-save] enabled=%u saved=%u",unsigned(next),unsigned(!launcherGameMenu.failed));
            }
            else if(action==16){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const bool next=!launcherGameMenu.storyLookahead;
                launcherGameMenu.failed=!direct::save_story_lookahead_settings(fontSettingsDirectory,games[selected].id,next);
                if(!launcherGameMenu.failed)launcherGameMenu.storyLookahead=next;
            }
            else if(action==14||action==15){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                bool& value=action==14?launcherGameMenu.forceIni:launcherGameMenu.forceTable;
                launcherGameMenu.failed=!direct::save_resolution_override(fontSettingsDirectory,games[selected].id,action==15,!value);
                if(!launcherGameMenu.failed)value=!value;
            }
            else if(action==13){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const bool next=!launcherGameMenu.autoPlatformTables;
                launcherGameMenu.failed=!direct::save_auto_platform_tables_settings(fontSettingsDirectory,games[selected].id,next);
                if(!launcherGameMenu.failed)launcherGameMenu.autoPlatformTables=next;
            }
            else if(action==7){
                sceIoMkdir(fontSettingsDirectory.c_str(),0777);
                const bool next=!launcherGameMenu.ignoreBackgroundAlpha;
                launcherGameMenu.failed=!direct::save_background_alpha_settings(fontSettingsDirectory,games[selected].id,next);
                if(!launcherGameMenu.failed)launcherGameMenu.ignoreBackgroundAlpha=next;
                direct::log("[game-background-alpha-save] ignore=%u saved=%u",unsigned(next),unsigned(!launcherGameMenu.failed));
            }
        }
        else if((pressed&SCE_CTRL_SELECT)||(touchEdge&&launcherIcons.footer(touch.report[0].x/2,touch.report[0].y/2,6))){
            launcherAboutOpen=true;
        }
        else if((pressed&SCE_CTRL_TRIANGLE)||(touchEdge&&launcherIcons.footer(touch.report[0].x/2,touch.report[0].y/2,3))){launcherIcons.toggle();}
        else if((pressed&SCE_CTRL_START)||(touchEdge&&launcherIcons.footer(touch.report[0].x/2,touch.report[0].y/2,5))){
            cpu3Setting.open();launcherSettingsMenu={};launcherSettingsMenu.shaderReadable=shaderReadable;launcherSettingsMenu.cacheReadable=cacheHudReadable;launcherSettingsMenu.debugReadable=debugReadable;launcherSettingsMenu.logReadable=logReadable;launcherSettingsOpen=true;
            launcherSettingsMenu.dmrRequested=dmr_read_setting();
        }
        else if(!games.empty()&&((pressed&SCE_CTRL_SQUARE)||(touchEdge&&launcherIcons.footer(touch.report[0].x/2,touch.report[0].y/2,2)))){
            launcherGameMenu={};launcherGameMenu.platform=direct::game_platform_index(direct::resolve_game_platform(platform_directory(games[selected])).name);launcherGameOpen=true;
            launcherGameMenu.emoteBackend=direct::effective_emote_backend(direct::load_emote_backend_settings(fontSettingsDirectory,games[selected].id));
            launcherGameMenu.emoteMesh=direct::load_emote_mesh_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.emoteGrid=direct::load_emote_grid_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.ignoreBackgroundAlpha=direct::load_background_alpha_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.largeImageCompression=direct::load_large_image_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.largeImageThreshold=direct::load_large_image_threshold_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.storyLookahead=direct::load_story_lookahead_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.audioFade=direct::load_audio_fade_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.autoPlatformTables=direct::load_auto_platform_tables_settings(fontSettingsDirectory,games[selected].id);
            launcherGameMenu.forceIni=direct::load_resolution_override(fontSettingsDirectory,games[selected].id,false);
            launcherGameMenu.forceTable=direct::load_resolution_override(fontSettingsDirectory,games[selected].id,true);
        }
        else if((pressed&SCE_CTRL_CROSS)||(touchEdge&&launcherIcons.footer(touch.report[0].x/2,touch.report[0].y/2,7))){launcherIcons.toggle_sort(games,selected);}
        else if(!games.empty()&&launcherCatalog.loaded()){
            launcherIcons.navigate(launcherIcons.repeat_buttons(pad.buttons,pressed,t0),selected,games.size());
            bool launch=pressed&SCE_CTRL_CIRCLE;
            if(touchEdge){const int x=touch.report[0].x/2,y=touch.report[0].y/2;
                const size_t hit=launcherIcons.hit(x,y,selected,games.size());
                if(hit<games.size()){if(hit==selected)launch=true;else selected=hit;}
                if(launcherIcons.footer(x,y,1))launch=true;
                if(launcherIcons.footer(x,y,4))launcherIcons.navigate(x<launcherIcons.page_midpoint()?SCE_CTRL_LTRIGGER:SCE_CTRL_RTRIGGER,selected,games.size());
            }
            if(launch&&games[selected].ready()){
                auto entry=std::move(games[selected]);
                restoreSelection=entry.id;
                launcherIcons.clear();
                launcherCatalog.release_for_game();
                direct::menu_close_launcher_glyphs();
                std::vector<art3m1s::GameEntry>().swap(games);
                selected=0;
                SceIoStat studyStat{};
                if(sceIoGetstat((entry.path+"/cache-study.scene").c_str(),&studyStat)>=0)
                    direct::cache_compression_study(entry.path,false);
                else if(sceIoGetstat((entry.path+"/texture-study.scene").c_str(),&studyStat)>=0)
                    direct::texture_study_demo(entry.path,false);
                else{art3m1s::save_last_game(entry.id);game=std::make_unique<Game>(std::move(entry));}
            }
        }
        const auto libraryProgress=launcherCatalog.loading();
        bool requestLauncherArtwork=false;
        direct::menu_launcher_glyphs(libraryVisible(),rebuildLauncherGlyphs);
        if(languageOpen)languageMenu.prepare();else if(resourceNoticeOpen)resourceNotice.prepare();else if(game)game->prepare();else if(launcherAboutOpen){launcherAbout.prepare();}else if(launcherClockOpen){launcherClockMenu.prepare(cpuClock,es4Clock);}else if(launcherSettingsOpen){launcherSettingsMenu.prepare();}else if(launcherFontOpen){if(!direct::fallback_menu_prepare())launcherFontOpen=false;}else if(launcherLargeImageOpen){launcherLargeImageMenu.prepare();}else if(launcherCpuCacheOpen){launcherCpuCacheMenu.prepare();}else if(launcherImageCacheOpen){launcherImageCacheMenu.prepare();}else if(launcherPsbOpen){launcherPsbMenu.prepare();}else if(launcherOgvOpen){launcherOgvMenu.prepare();}else if(launcherImageCompressionOpen){launcherImageCompressionMenu.prepare();}else if(launcherGameOpen){launcherGameMenu.prepare(games[selected].id.c_str());}else{
            if(launcherCatalog.loaded())requestLauncherArtwork=launcherIcons.prepare(games,selected,launcherCatalog);
            if(libraryProgress.active||rebuildLauncherGlyphs)direct::LauncherLibrary::prepare_loading();
            if(!games.empty()&&games[selected].id=="TEST_SHADERS_EXTERNAL")direct::ui_prepare(externalDemoHelp,18);

        }
        const uint64_t clockStart=sceKernelGetProcessTimeWide();
        if(!game){cpuClock.skip_active(false);es4Clock.skip_active(false);}
        scene_clock_active(
            (cpuClock.settings.effectPan!=0||es4Clock.settings.effectPan!=0)&&game&&game->effect_pan_active(),
            (cpuClock.settings.emote!=0||es4Clock.settings.emote!=0)&&game&&game->emote_active(),
            (cpuClock.settings.particle!=0||es4Clock.settings.particle!=0)&&game&&game->particle_active(),
            (cpuClock.settings.mask!=0||es4Clock.settings.mask!=0)&&game&&game->image_mask_active());
        const uint64_t clockDone=sceKernelGetProcessTimeWide();
        bool showCacheHud=cacheHudEnabled&&game&&game->phase==4&&!game->loading.pending&&game->error.empty();
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(game&&game->hostMenu)showCacheHud=false;
#endif
        const bool updateLauncherVisible=libraryVisible()&&launcherCatalog.loaded()&&!libraryProgress.active;
        if(updateLauncherVisible)updateCheck.start();
        updateCheck.tick(updateLauncherVisible);
        if(updateCheck.completed()&&!updateReported){updateReported=true;direct::log("[update-check] %s newer=%s",updateCheck.diagnostic().c_str(),updateCheck.tag().c_str());}
        const bool showUpdate=updateCheck.visible(updateLauncherVisible);
        if(showUpdate)direct::prepare_update_notice(updateCheck);
        direct::performance_hud_preparation(true);
        cacheHud.prepare(showCacheHud,sceKernelGetProcessTimeWide());
        bool showPerformanceHud=direct::performanceHudEnabled&&game&&game->phase==4&&game->error.empty();
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(game&&game->hostMenu)showPerformanceHud=false;
#endif
        performanceHud.prepare(showPerformanceHud,t0);
        direct::performance_hud_preparation(false);
        if(!host_video_fullscreen_active())host_prepare_effect_cache(game?game->runtime:nullptr);
        direct::menu_flush_launcher_atlas();
        const uint64_t t2=sceKernelGetProcessTimeWide();direct::begin();
        direct::menuTextOffsetY=libraryVisible()?0.0f:direct::kMenuTextOffsetY;
        if(languageOpen)languageMenu.draw();else if(resourceNoticeOpen)resourceNotice.draw();else if(game)game->draw();else if(launcherAboutOpen){launcherAbout.draw();}else if(launcherClockOpen){launcherClockMenu.draw(cpuClock,es4Clock);}else if(launcherSettingsOpen){launcherSettingsMenu.draw(cpu3Setting,shaderSettings,cacheHudEnabled,debugEnabled,logEnabled,direct::performanceHudEnabled,direct::performanceHudReadable,rgbaMaskCompatibility,rgbaMaskReadable);}else if(launcherFontOpen){launcherFontMenu.draw();}else if(launcherLargeImageOpen){launcherLargeImageMenu.draw();}else if(launcherCpuCacheOpen){launcherCpuCacheMenu.draw();}else if(launcherImageCacheOpen){launcherImageCacheMenu.draw();}else if(launcherPsbOpen){launcherPsbMenu.draw();}else if(launcherOgvOpen){launcherOgvMenu.draw();}else if(launcherImageCompressionOpen){launcherImageCompressionMenu.draw();}else if(launcherGameOpen){launcherGameMenu.draw(games[selected].id.c_str());}else{
            if(launcherCatalog.loaded())launcherIcons.draw(games,selected);
            if(libraryProgress.active)direct::LauncherLibrary::draw_loading(libraryProgress,t0);
            if(!libraryProgress.active&&!showUpdate&&!games.empty()&&games[selected].id=="TEST_SHADERS_EXTERNAL")direct::ui_text(32,482,18,externalDemoHelp);
        }
        direct::performance_scene_snapshot();
        cacheHud.draw();performanceHud.draw();
        if(showUpdate)direct::draw_update_notice(updateCheck);
        direct::menuTextOffsetY=direct::kMenuTextOffsetY;
        art3m1s_gxm_loading_frame(!game||(game->loading.pending&&!game->gameFrameDrawn)||!game->error.empty());
        direct::end();const uint64_t t3=sceKernelGetProcessTimeWide();art3m1s_gxm_finish_host_frame();
        if(libraryVisible()&&launcherCatalog.loaded()&&launcherCatalog.io_idle())direct::menu_save_launcher_glyphs(t3);
        if(requestLauncherArtwork)
            launcherCatalog.request_page_artwork(games,selected,launcherIcons.count(),launcherIcons.covers);
        if(!startupPresented){startupPresented=true;direct::log("[startup-ready] at_us=%llu debug=%d; first launcher frame submitted",(unsigned long long)t3,int(debugEnabled));}
        if(game)game->loading_frame_complete(sceKernelGetProcessTimeWide());
        if(!game&&launcherLargeImageOpen&&launcherLargeImageMenu.scanPending){
            bool failed=false;auto folders=direct::large_image_scan_folders(games[selected].path,failed);
            launcherLargeImageMenu.scanned(std::move(folders),failed);
        }
        if(!game&&launcherCpuCacheOpen&&launcherCpuCacheMenu.scanPending){
            bool failed=false;auto folders=direct::cpu_cache_scan_folders(games[selected].path,failed);
            launcherCpuCacheMenu.scanned(std::move(folders),failed);
        }
        if(!game&&launcherGameOpen&&!launcherImageCompressionOpen&&!launcherLargeImageOpen&&!launcherCpuCacheOpen&&!launcherImageCacheOpen&&!launcherPsbOpen&&!launcherOgvOpen&&launcherGameMenu.resourcesPending){
            // Present the checking label before opening indexes. Run once per
            // menu visit, not during drawing or every platform-button press.
            const auto save=std::string(art3m1s::kDataRoot)+"/saves/"+games[selected].id;
            const int probe=host_files_probe_platform_resources(games[selected].path.c_str(),save.c_str(),launcherGameMenu.resources);
            launcherGameMenu.resourcesPending=false;
            direct::log("[platform-resources] result=%d vita=%d windows=%d switch=%d android=%d ios=%d ps4=%d",probe,
                launcherGameMenu.resources[0],launcherGameMenu.resources[1],launcherGameMenu.resources[2],
                launcherGameMenu.resources[3],launcherGameMenu.resources[4],launcherGameMenu.resources[5]);
        }
#ifdef DIRECT_SEMANTIC_CONTROLS
        if(game)game->host_menu_presented();
#endif
        uint64_t now=sceKernelGetProcessTimeWide();mediaUs+=t1-t0;logicUs+=t2-t1;clockUs+=clockDone-clockStart;postUs+=t2-clockDone;presentUs+=t3-t2;captureUs+=now-t3;
        performanceHud.record(now,t1-t0,t2-t1,now-t2,direct::performance_frame_complete());
        ++samples;maxUs=std::max(maxUs,now-t0);if(now-t0>20000)++slowFrames;
        // Bounded, queued diagnostics: retain individual transition spikes
        // instead of attributing a five-second aggregate to one frame.
        static unsigned spikeReports=0,spikeSuppressed=0;
        if(now-t0>=40000){
            if(spikeReports<8){
                ++spikeReports;
                direct::log("[frame-spike] at_us=%llu total_us=%llu media_us=%llu logic_menu_us=%llu direct_present_us=%llu capture_us=%llu",
                    (unsigned long long)now,(unsigned long long)(now-t0),(unsigned long long)(t1-t0),
                    (unsigned long long)(t2-t1),(unsigned long long)(t3-t2),(unsigned long long)(now-t3));
            }else ++spikeSuppressed;
        }
        if(now-heartbeat>5000000){heartbeat=now;
            SceIoStat threadWatchStat{};
            if(direct::diagnostic_stat("ux0:data/art3m1s-gxm/thread-watch.flag",&threadWatchStat)>=0)host_thread_watch_sample();
            if(spikeSuppressed)direct::log("[frame-spike] suppressed=%u at_us=%llu",spikeSuppressed,(unsigned long long)now);
            spikeReports=spikeSuppressed=0;
#ifdef DIRECT_RESOURCE_LEDGER
            art3m1s_resource_report();
#endif
#ifdef DIRECT_HEAP_DIAGNOSTICS
            // mallinfo takes the allocator lock; sample only on the existing
            // five-second heartbeat, before logging allocates formatting data.
            SceKernelFreeMemorySizeInfo memoryInfo{};memoryInfo.size=sizeof(memoryInfo);
            const int memoryResult=sceKernelGetFreeMemorySize(&memoryInfo);
            if(memoryResult>=0)direct::log("[memory-pressure] at_us=%llu user_free=%u cdram_free=%u phycont_free=%u",(unsigned long long)now,memoryInfo.size_user,memoryInfo.size_cdram,memoryInfo.size_phycont);
            const auto mem=direct::performance_memory_snapshot();
            direct::log("[memory-accounting] heap_valid=%d heap_used=%llu heap_arena=%llu heap_free=%llu ledger_valid=%d heap_tracked=%llu heap_other_valid=%d heap_other=%llu heap_overcount=%llu cdram_tracked=%llu uncached_tracked=%llu ledger_faults=%llu ram_free_valid=%d cdram_free_valid=%d process_total=unknown; owners are subsets, retired is included in live",
                int(mem.heapValid),(unsigned long long)mem.heapUsed,(unsigned long long)mem.heapArena,(unsigned long long)mem.heapFree,
                int(mem.ledgerValid),(unsigned long long)mem.ledger[4],int(mem.heapOtherValid),(unsigned long long)mem.heapOther,(unsigned long long)mem.heapOvercount,
                (unsigned long long)mem.ledger[41],(unsigned long long)mem.ledger[78],(unsigned long long)mem.ledger[2],int(mem.ramFreeValid),int(mem.vramFreeValid));
            const auto heap=mallinfo();
            direct::log("[heap-perf] at_us=%llu arena=%d used=%d free=%d free_chunks=%d top=%d heap_limit=%u; newlib bytes, top is not largest free block",
                (unsigned long long)now,heap.arena,heap.uordblks,heap.fordblks,heap.ordblks,heap.keepcost,_newlib_heap_size_user);
#endif
#ifdef DIRECT_DEFERRED_FINISH_CANDIDATE
            static direct::WaitStats previousWaits{};auto waits=direct::deferred_wait_stats();
            uint64_t averages[unsigned(direct::WaitSite::Count)]{},totalWait=0;
            for(unsigned i=0;i<unsigned(direct::WaitSite::Count);++i){
                auto elapsed=waits.microseconds[i]-previousWaits.microseconds[i];
                averages[i]=elapsed/samples;totalWait+=elapsed;
            }
            previousWaits=waits;
            direct::log("[gxm-wait] frames=%u end_avg_us=%llu begin_avg_us=%llu update_avg_us=%llu destroy_avg_us=%llu readback_avg_us=%llu explicit_avg_us=%llu mode_avg_us=%llu total_avg_us=%llu at_us=%llu; total includes waits outside end",
                samples,(unsigned long long)averages[0],(unsigned long long)averages[1],(unsigned long long)averages[2],
                (unsigned long long)averages[3],(unsigned long long)averages[4],(unsigned long long)averages[5],
                (unsigned long long)averages[6],(unsigned long long)(totalWait/samples),(unsigned long long)now);
#endif
#ifdef DIRECT_RECOVERED_PACKET
            uint64_t packetParts[8]{};art3m1s_recovery_take_packet_profile(packetParts);
            if(packetParts[0])direct::log("[packet-parts] samples=%llu reserve_us=%llu validate_us=%llu copy_us=%llu mesh_us=%llu meshes=%llu command_us=%llu destroy_us=%llu; sparse owner totals; mesh includes validate/copy/reserve",
                packetParts[0],packetParts[1],packetParts[2],packetParts[3],packetParts[4],packetParts[5],packetParts[6],packetParts[7]);
            uint64_t poseProfile[6]{};art3m1s_recovery_take_pose_profile(poseProfile);
            if(poseProfile[0])direct::log("[recovered-pose] frames=%llu eval_us=%llu vertices_us=%llu packet_us=%llu sprites=%llu rebuilt=%llu; window totals including worker waits",
                (unsigned long long)poseProfile[0],(unsigned long long)poseProfile[1],(unsigned long long)poseProfile[2],
                (unsigned long long)poseProfile[3],(unsigned long long)poseProfile[4],(unsigned long long)poseProfile[5]);
            uint64_t dirty[7]{};art3m1s_recovery_take_dirty_profile(dirty);
            if(dirty[0])direct::log("[pose-dirty] captures=%llu geometry=%llu base_inputs=%llu deform_only=%llu uv=%llu color=%llu reset=%llu; counts overlap except base/deform",dirty[0],dirty[1],dirty[2],dirty[3],dirty[4],dirty[5],dirty[6]);
            uint64_t vertexParts[3]{};art3m1s_recovery_take_vertex_parts(vertexParts);
            if(vertexParts[0])direct::log("[vertex-parts] samples=%llu deform_us=%llu pack_us=%llu; sparse CPU sums across workers, not wall time",vertexParts[0],vertexParts[1],vertexParts[2]);
            uint64_t parts[10]{};art3m1s_recovery_take_pose_parts(parts);
            if(parts[0])direct::log("[pose-parts] samples=%llu local_us=%llu parent_sync_us=%llu affine_anchor_us=%llu patch_us=%llu color_us=%llu events_us=%llu anchor_publish_us=%llu combined_us=%llu layers=%llu; sparse totals; combined subset of patch",
                parts[0],parts[1],parts[2],parts[3],parts[4],parts[5],parts[6],parts[7],parts[8],parts[9]);
            uint64_t recoveredProfile[6]{};art3m1s_recovery_take_profile(recoveredProfile);
            direct::log("[recovered-perf] capture_us=%llu replay_us=%llu prepare_us=%llu advance_us=%llu captures=%llu replays=%llu at_us=%llu; CPU wall including waits, window totals",
                (unsigned long long)recoveredProfile[0],(unsigned long long)recoveredProfile[1],(unsigned long long)recoveredProfile[2],
                (unsigned long long)recoveredProfile[3],(unsigned long long)recoveredProfile[4],(unsigned long long)recoveredProfile[5],(unsigned long long)sceKernelGetProcessTimeWide());
#endif
            direct::log("[frame-perf] frames=%u media_avg_us=%llu logic_menu_avg_us=%llu direct_present_avg_us=%llu capture_avg_us=%llu max_us=%llu over20ms=%u at_us=%llu; wall includes waits",
                samples,(unsigned long long)(mediaUs/samples),(unsigned long long)(logicUs/samples),(unsigned long long)(presentUs/samples),(unsigned long long)(captureUs/samples),(unsigned long long)maxUs,slowFrames,(unsigned long long)now);
            direct::log("[host-logic-parts] frames=%u dispatch_avg_us=%llu clock_avg_us=%llu post_avg_us=%llu",
                samples,(unsigned long long)((logicUs-clockUs-postUs)/samples),
                (unsigned long long)(clockUs/samples),(unsigned long long)(postUs/samples));
            mediaUs=logicUs=presentUs=captureUs=maxUs=clockUs=postUs=0;samples=slowFrames=0;
            report_log_timing();flush_log();}
    }
    performanceHud.prepare(false,sceKernelGetProcessTimeWide());cacheHud.prepare(false,sceKernelGetProcessTimeWide());game.reset();launcherCatalog.suspend();launcherIcons.clear();direct::menu_close_launcher_glyphs();direct::menu_release();cpuClock.shutdown();es4Clock.shutdown();report_cpu_clock("exit");direct::prepare_process_exit();sceAppUtilShutdown();
#ifdef DIRECT_RESOURCE_LEDGER
    art3m1s_resource_report();
#endif
    direct::log("direct host clean exit");logQueue.stop();if(output){std::fclose(output);output=nullptr;}
    sceKernelExitProcess(0);return 0;
}
