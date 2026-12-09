# StealSM

This addon allows stealing the SM handle from the nnSdk module for hk::sm::ServiceManager.

To use, set:
- `$nn_sm_SmServiceObject` to the SM service object pointer global variable when nnSdk is before 12.0.0 (before tipc)
- `$nn_sm_SmServiceHandle` to the SM handle global variable when nnSdk is 12.0.0 or newer (after tipc)
in sail.
