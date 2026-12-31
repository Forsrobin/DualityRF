add_library(duality_pipeline STATIC
    AutoCaptureTrigger.h
    AutoCaptureTrigger.cpp
    RemoteController.h
    RemoteController.cpp
    CapturePipeline.h
    CapturePipeline.cpp
    RecordingAnalyzer.h
    RecordingAnalyzer.cpp
    PlaybackPipeline.h
    PlaybackPipeline.cpp
    TransmitPipeline.h
    TransmitPipeline.cpp
    RepeaterPipeline.h
    RepeaterPipeline.cpp
)

target_link_libraries(duality_pipeline
    PUBLIC
        duality_core
        duality_sdr
        duality_dsp
        duality_storage
)
