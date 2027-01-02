//! Resultados HID de Horizon, equivalentes a `src/hid_core/hid_result.h`.
//! No implementa IPC de HID ni controladores emulados.

use karvex_common::{ErrorModule, ResultCode};

pub const PALMA_RESULT_SUCCESS: ResultCode = ResultCode::new(ErrorModule::HID, 0);

pub const RESULT_TOUCH_NOT_INITIALIZED: ResultCode = ResultCode::new(ErrorModule::HID, 41);
pub const RESULT_TOUCH_OVERFLOW: ResultCode = ResultCode::new(ErrorModule::HID, 42);

pub const NPAD_INVALID_HANDLE: ResultCode = ResultCode::new(ErrorModule::HID, 100);
pub const NPAD_DEVICE_INDEX_OUT_OF_RANGE: ResultCode = ResultCode::new(ErrorModule::HID, 107);

pub const RESULT_VIBRATION_NOT_INITIALIZED: ResultCode = ResultCode::new(ErrorModule::HID, 121);
pub const RESULT_VIBRATION_INVALID_STYLE_INDEX: ResultCode = ResultCode::new(ErrorModule::HID, 122);
pub const RESULT_VIBRATION_INVALID_NPAD_ID: ResultCode = ResultCode::new(ErrorModule::HID, 123);
pub const RESULT_VIBRATION_DEVICE_INDEX_OUT_OF_RANGE: ResultCode =
    ResultCode::new(ErrorModule::HID, 124);
pub const RESULT_VIBRATION_STRENGTH_OUT_OF_RANGE: ResultCode =
    ResultCode::new(ErrorModule::HID, 126);
pub const RESULT_VIBRATION_ARRAY_SIZE_MISMATCH: ResultCode = ResultCode::new(ErrorModule::HID, 131);

pub const INVALID_SIX_AXIS_FUSION_RANGE: ResultCode = ResultCode::new(ErrorModule::HID, 423);

pub const RESULT_NFC_IS_NOT_READY: ResultCode = ResultCode::new(ErrorModule::HID, 461);
pub const RESULT_NFC_XCD_HANDLE_IS_NOT_INITIALIZED: ResultCode =
    ResultCode::new(ErrorModule::HID, 464);
pub const RESULT_IR_SENSOR_IS_NOT_READY: ResultCode = ResultCode::new(ErrorModule::HID, 501);

pub const RESULT_GESTURE_OVERFLOW: ResultCode = ResultCode::new(ErrorModule::HID, 522);
pub const RESULT_GESTURE_NOT_INITIALIZED: ResultCode = ResultCode::new(ErrorModule::HID, 523);

pub const RESULT_MCU_IS_NOT_READY: ResultCode = ResultCode::new(ErrorModule::HID, 541);

pub const NPAD_IS_DUAL_JOYCON: ResultCode = ResultCode::new(ErrorModule::HID, 601);
pub const NPAD_IS_SAME_TYPE: ResultCode = ResultCode::new(ErrorModule::HID, 602);
pub const RESULT_NPAD_IS_NOT_PRO_CONTROLLER: ResultCode = ResultCode::new(ErrorModule::HID, 604);

pub const RESULT_INVALID_NPAD_ID: ResultCode = ResultCode::new(ErrorModule::HID, 709);
pub const RESULT_NPAD_NOT_CONNECTED: ResultCode = ResultCode::new(ErrorModule::HID, 710);
pub const RESULT_NPAD_HANDLER_OVERFLOW: ResultCode = ResultCode::new(ErrorModule::HID, 711);
pub const RESULT_NPAD_HANDLER_NOT_INITIALIZED: ResultCode = ResultCode::new(ErrorModule::HID, 712);
pub const RESULT_INVALID_ARRAY_SIZE: ResultCode = ResultCode::new(ErrorModule::HID, 715);
pub const RESULT_UNDEFINED_STYLESET: ResultCode = ResultCode::new(ErrorModule::HID, 716);
pub const RESULT_MULTIPLE_STYLE_SET_SELECTED: ResultCode = ResultCode::new(ErrorModule::HID, 717);

pub const RESULT_APPLET_RESOURCE_OVERFLOW: ResultCode = ResultCode::new(ErrorModule::HID, 1041);
pub const RESULT_APPLET_RESOURCE_NOT_INITIALIZED: ResultCode =
    ResultCode::new(ErrorModule::HID, 1042);
pub const RESULT_SHARED_MEMORY_NOT_INITIALIZED: ResultCode =
    ResultCode::new(ErrorModule::HID, 1043);
pub const RESULT_ARUID_NO_AVAILABLE_ENTRIES: ResultCode = ResultCode::new(ErrorModule::HID, 1044);
pub const RESULT_ARUID_ALREADY_REGISTERED: ResultCode = ResultCode::new(ErrorModule::HID, 1046);
pub const RESULT_ARUID_NOT_REGISTERED: ResultCode = ResultCode::new(ErrorModule::HID, 1047);

pub const RESULT_NPAD_RESOURCE_OVERFLOW: ResultCode = ResultCode::new(ErrorModule::HID, 2001);
pub const RESULT_NPAD_RESOURCE_NOT_INITIALIZED: ResultCode =
    ResultCode::new(ErrorModule::HID, 2002);

pub const INVALID_PALMA_HANDLE: ResultCode = ResultCode::new(ErrorModule::HID, 3302);

pub const INVALID_PROCESSOR_STATE: ResultCode = ResultCode::new(ErrorModule::Irsensor, 78);
pub const INVALID_IR_CAMERA_HANDLE: ResultCode = ResultCode::new(ErrorModule::Irsensor, 204);

/// Nombre estable del crate.
pub const CRATE_NAME: &str = "karvex-hid";

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn hid_results_keep_eden_module_and_description() {
        assert_eq!(PALMA_RESULT_SUCCESS.module(), Some(ErrorModule::HID));
        assert_eq!(PALMA_RESULT_SUCCESS.description(), 0);
        assert_eq!(PALMA_RESULT_SUCCESS.raw(), 202);
        assert_eq!(
            RESULT_TOUCH_NOT_INITIALIZED.module(),
            Some(ErrorModule::HID)
        );
        assert_eq!(RESULT_TOUCH_NOT_INITIALIZED.description(), 41);
        assert_eq!(INVALID_PALMA_HANDLE.description(), 3302);
        assert_eq!(
            INVALID_PROCESSOR_STATE.module(),
            Some(ErrorModule::Irsensor)
        );
        assert_eq!(INVALID_PROCESSOR_STATE.description(), 78);
        assert_eq!(INVALID_IR_CAMERA_HANDLE.description(), 204);
        assert_eq!(RESULT_TOUCH_NOT_INITIALIZED.raw(), 202 | (41 << 9));
    }
}
