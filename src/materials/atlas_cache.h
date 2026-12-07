#ifndef OCTOPATH_GOND_ATLAS_CACHE_H
#define OCTOPATH_GOND_ATLAS_CACHE_H

#include "diagnostics/diagnostic.h"
#include "surface_finish_snapshot.h"

#include <array>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <map>

namespace octopath_gond::materials {

/// Shares readable images by texture and successful extractions by pixel
/// bounds and resize policy. Failures last only for the current palette.
class AtlasCache {
	using RegionKey = std::array<int, 5>;
	/// Cached source image, extracted regions, and current-attempt failures.
	struct CachedAtlas {
		/// Reads the source image and initializes the per-atlas cache.
		explicit CachedAtlas(const godot::Ref<godot::Texture2D> &source);

		godot::Ref<godot::Texture2D> texture;
		diagnostics::Result<godot::Ref<godot::Image>> image;
		std::map<RegionKey, godot::Ref<godot::ImageTexture>> regions;
		std::map<RegionKey, diagnostics::Failure> failed_regions;
		bool used = false;
	};

	std::map<const godot::Texture2D *, CachedAtlas> atlases_;

public:
	/// An empty successful reference denotes an intentionally untextured
	/// finish.
	[[nodiscard]] diagnostics::Result<godot::Ref<godot::ImageTexture>>
	resolve_texture(const SurfaceFinishSnapshot &finish);

	/// Discards unused atlases and transient failures after resolving a
	/// palette.
	void finish_generation();
	/// Discards all cached atlas images and extracted regions.
	void clear();
};

} // namespace octopath_gond::materials

#endif
