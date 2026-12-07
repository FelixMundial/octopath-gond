#ifndef EXAMPLE_REGISTER_TYPES_H
#define EXAMPLE_REGISTER_TYPES_H

/// Declares a no-argument initialization function; the extension entry point
/// currently registers a separate callback that takes an initialization level.
void initialize_gdextension_types();
/// Declares a no-argument uninitialization function, distinct from the
/// level-taking extension callback.
void uninitialize_gdextension_types();

#endif // EXAMPLE_REGISTER_TYPES_H