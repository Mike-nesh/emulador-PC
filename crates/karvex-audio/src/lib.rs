//! Resultados de audio de Horizon, equivalentes a `src/audio_core/errors.h`.
//! No implementa el mezclador, el ADSP ni las salidas del anfitrión.

use karvex_common::{ErrorModule, ResultCode};

pub const RESULT_NOT_FOUND: ResultCode = ResultCode::new(ErrorModule::Audio, 1);
pub const RESULT_OPERATION_FAILED: ResultCode = ResultCode::new(ErrorModule::Audio, 2);
pub const RESULT_INVALID_SAMPLE_RATE: ResultCode = ResultCode::new(ErrorModule::Audio, 3);
pub const RESULT_INSUFFICIENT_BUFFER: ResultCode = ResultCode::new(ErrorModule::Audio, 4);
pub const RESULT_OUT_OF_SESSIONS: ResultCode = ResultCode::new(ErrorModule::Audio, 5);
pub const RESULT_BUFFER_COUNT_REACHED: ResultCode = ResultCode::new(ErrorModule::Audio, 8);
pub const RESULT_INVALID_CHANNEL_COUNT: ResultCode = ResultCode::new(ErrorModule::Audio, 10);
pub const RESULT_INVALID_UPDATE_INFO: ResultCode = ResultCode::new(ErrorModule::Audio, 41);
pub const RESULT_INVALID_ADDRESS_INFO: ResultCode = ResultCode::new(ErrorModule::Audio, 42);
pub const RESULT_NOT_SUPPORTED: ResultCode = ResultCode::new(ErrorModule::Audio, 513);
pub const RESULT_INVALID_HANDLE: ResultCode = ResultCode::new(ErrorModule::Audio, 1536);
pub const RESULT_INVALID_REVISION: ResultCode = ResultCode::new(ErrorModule::Audio, 1537);
pub const RESULT_INVALID_ARGUMENT: ResultCode = ResultCode::new(ErrorModule::Audio, 900);

pub const RESULT_LIB_OPUS_ALLOC_FAIL: ResultCode = ResultCode::new(ErrorModule::HwOpus, 7);
pub const RESULT_INPUT_DATA_TOO_SMALL: ResultCode = ResultCode::new(ErrorModule::HwOpus, 8);
pub const RESULT_LIB_OPUS_INVALID_STATE: ResultCode = ResultCode::new(ErrorModule::HwOpus, 6);
pub const RESULT_LIB_OPUS_UNIMPLEMENTED: ResultCode = ResultCode::new(ErrorModule::HwOpus, 5);
pub const RESULT_LIB_OPUS_INVALID_PACKET: ResultCode = ResultCode::new(ErrorModule::HwOpus, 17);
pub const RESULT_LIB_OPUS_INTERNAL_ERROR: ResultCode = ResultCode::new(ErrorModule::HwOpus, 4);
pub const RESULT_BUFFER_TOO_SMALL: ResultCode = ResultCode::new(ErrorModule::HwOpus, 3);
pub const RESULT_LIB_OPUS_BAD_ARG: ResultCode = ResultCode::new(ErrorModule::HwOpus, 2);
pub const RESULT_INVALID_OPUS_DSP_RETURN_CODE: ResultCode =
    ResultCode::new(ErrorModule::HwOpus, 259);
pub const RESULT_OUT_OF_OPUS_DECODERS: ResultCode = ResultCode::new(ErrorModule::HwOpus, 385);
pub const RESULT_INVALID_OPUS_SAMPLE_RATE: ResultCode = ResultCode::new(ErrorModule::HwOpus, 1001);
pub const RESULT_INVALID_OPUS_CHANNEL_COUNT: ResultCode =
    ResultCode::new(ErrorModule::HwOpus, 1002);

/// Nombre estable del crate.
pub const CRATE_NAME: &str = "karvex-audio";

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn audio_results_keep_eden_module_and_description() {
        assert_eq!(RESULT_NOT_FOUND.module(), Some(ErrorModule::Audio));
        assert_eq!(RESULT_NOT_FOUND.description(), 1);
        assert_eq!(RESULT_INVALID_ARGUMENT.description(), 900);
        assert_eq!(RESULT_INVALID_HANDLE.description(), 1536);
        assert_eq!(RESULT_LIB_OPUS_BAD_ARG.module(), Some(ErrorModule::HwOpus));
        assert_eq!(RESULT_LIB_OPUS_BAD_ARG.description(), 2);
        assert_eq!(RESULT_INVALID_OPUS_CHANNEL_COUNT.description(), 1002);
        assert_eq!(RESULT_NOT_FOUND.raw(), 153 | (1 << 9));
    }
}
