use std::mem::{align_of, offset_of, size_of};

#[repr(C)]
#[derive(Clone, Copy)]
pub struct Probe {
    size: u32,
    version: u32,
    challenge: u64,
}

const _: () = {
    assert!(size_of::<Probe>() == 16);
    assert!(align_of::<Probe>() == 8);
    assert!(offset_of!(Probe, size) == 0);
    assert!(offset_of!(Probe, version) == 4);
    assert!(offset_of!(Probe, challenge) == 8);
};

const BAD_SIZE: i32 = -1;
const BAD_VERSION: i32 = -2;
const MISSING_CALLBACK: i32 = -3;
const BAD_RESPONSE: i32 = -4;

// SAFETY: symbole privé unique, signature C définie dans native/jni/abi_probe.h.
// La requête est copiée et le rappel synchrone ne survit pas à cet appel.
#[unsafe(no_mangle)]
pub extern "C" fn corvusretro_validate_probe(
    probe: Probe,
    reply: Option<extern "C" fn(u64) -> u64>,
) -> i32 {
    if probe.size != size_of::<Probe>() as u32 {
        return BAD_SIZE;
    }
    if probe.version != 1 {
        return BAD_VERSION;
    }
    let Some(reply) = reply else {
        return MISSING_CALLBACK;
    };
    if reply(probe.challenge) != !probe.challenge {
        return BAD_RESPONSE;
    }
    0
}

#[cfg(test)]
mod tests {
    use super::*;

    const VALID: Probe = Probe {
        size: 16,
        version: 1,
        challenge: u64::MAX,
    };

    extern "C" fn invert(value: u64) -> u64 {
        !value
    }

    #[test]
    fn validates_header_before_callback() {
        for size in [0, 15, 17, u32::MAX] {
            let probe = Probe { size, ..VALID };
            assert_eq!(corvusretro_validate_probe(probe, None), BAD_SIZE);
        }
        for version in [0, 2, u32::MAX] {
            let probe = Probe { version, ..VALID };
            assert_eq!(corvusretro_validate_probe(probe, None), BAD_VERSION);
        }
    }

    #[test]
    fn checks_callback_and_response() {
        extern "C" fn echo(value: u64) -> u64 {
            value
        }

        assert_eq!(corvusretro_validate_probe(VALID, None), MISSING_CALLBACK);
        assert_eq!(corvusretro_validate_probe(VALID, Some(echo)), BAD_RESPONSE);
        assert_eq!(corvusretro_validate_probe(VALID, Some(invert)), 0);
    }
}
