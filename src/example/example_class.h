#pragma once

#include "godot_cpp/classes/ref_counted.hpp"
#include "godot_cpp/classes/wrapped.hpp"
#include "godot_cpp/variant/variant.hpp"

using namespace godot;

/// Minimal GDExtension example used by the example scene.
class ExampleClass : public RefCounted {
	// NOLINTNEXTLINE(modernize-use-auto)
	GDCLASS(ExampleClass, RefCounted)

protected:
	static void _bind_methods();

public:
	ExampleClass() = default;
	~ExampleClass() override = default;

	/// Prints the Godot Variant type identifier of the supplied value.
	void print_type(const Variant &p_variant) const;
};
