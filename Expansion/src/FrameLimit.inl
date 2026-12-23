// Use Ori's native slider navigation, drag handling, hold acceleration and sounds.
namespace limits=genesis::frame_limit;
app::GameSettings* graphics_settings(){
    return app::classes::types::GameSettings::get_class()->static_fields->Instance;
}
float& fps_display(){
    return app::classes::types::FPSLimitSlider::get_class()->static_fields->m_displayValue;
}
void configure_limit(app::FPSLimitSlider* slider){
    auto& bar=slider->fields._;
    bar.MinValue=limits::minimum;
    bar.MaxValue=limits::unlimited;
    bar.m_step=limits::step;
    if(bar.DefaultValue==limits::nativeOff || bar.DefaultValue==-1)bar.DefaultValue=limits::unlimited;
    if(auto* settings=graphics_settings())fps_display()=float(limits::display(settings->fields.m_targetFramerate));
}
IL2CPP_INTERCEPT(void,FPSLimitSlider,Awake,app::FPSLimitSlider* self){
    next::FPSLimitSlider::Awake(self);
    configure_limit(self);
}
IL2CPP_INTERCEPT(void,FPSLimitSlider,OnEnable,app::FPSLimitSlider* self){
    next::FPSLimitSlider::OnEnable(self);
    configure_limit(self);
}
IL2CPP_INTERCEPT(void,FPSLimitSlider,set_Value,app::FPSLimitSlider* self,float value){
    next::FPSLimitSlider::set_Value(self,float(limits::snap(value)));
}
IL2CPP_INTERCEPT(bool,FPSLimitSlider,IsFPSLimitOff){
    return fps_display()>limits::maximum;
}
IL2CPP_INTERCEPT(app::String*,FPSLimitSlider,GetValueToDisplay,app::FPSLimitSlider* self){
    if(fps_display()>limits::maximum){
        auto* settings=graphics_settings();
        return il2cpp::string_new(settings && settings->fields.m_vsync?"Unlimited (V-Sync)":"Unlimited");
    }
    return next::FPSLimitSlider::GetValueToDisplay(self);
}
// Both original setters inline the 200 FPS cutoff. Use the same global
// settings field and TimeUtility path, including native V-Sync arbitration.
void apply_limit(app::GameSettings* settings,int position){
    settings->fields.m_targetFramerate=limits::save(position);
    app::classes::TimeUtility::set_targetFrameRate(limits::target(position));
}
IL2CPP_INTERCEPT(void,FPSLimitSlider,ApplyValueOnSliderReleased,app::FPSLimitSlider* self){
    if(auto* settings=graphics_settings())apply_limit(settings,limits::display(int(fps_display())));
    else next::FPSLimitSlider::ApplyValueOnSliderReleased(self);
}
IL2CPP_INTERCEPT(void,GameSettings,set_TargetFramerate,app::GameSettings* self,int32_t value){
    if(limits::extended(value))apply_limit(self,value);
    else next::GameSettings::set_TargetFramerate(self,value);
}
