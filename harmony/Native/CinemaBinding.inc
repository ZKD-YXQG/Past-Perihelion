// Game-owned message bridge. The player controls live in ArkUI. UE owns the
// play request, and completes the cut on its game thread only.
extern "C" int PPFilmRequest();
extern "C" void PPFilmNotify(int Ticket,int Event);

static napi_value PPReadFilm(napi_env Env, napi_callback_info){
    napi_value Value=nullptr;
    if(napi_create_int32(Env,PPFilmRequest(),&Value)!=napi_ok)return nullptr;
    return Value;
}
static napi_value PPWriteFilm(napi_env Env, napi_callback_info Info){
    size_t Count=2;
    napi_value Args[2],Undefined=nullptr;
    int32_t Ticket=0,Event=0;
    if(napi_get_cb_info(Env,Info,&Count,Args,nullptr,nullptr)==napi_ok && Count==2 &&
       napi_get_value_int32(Env,Args[0],&Ticket)==napi_ok && napi_get_value_int32(Env,Args[1],&Event)==napi_ok){
        PPFilmNotify(Ticket,Event);
    }
    napi_get_undefined(Env,&Undefined);
    return Undefined;
}
