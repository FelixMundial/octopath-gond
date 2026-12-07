#include "atlas_cache.h"

#include "diagnostics/diagnostic.h"

#include <expected>

using namespace godot;
using namespace octopath_gond::diagnostics;

namespace octopath_gond::materials {

namespace {

constexpr int TILE_RESOLUTION = 64;

/// A whole cell is normalized to the tile resolution. A crop keeps its
/// original dimensions even when it happens to cover the entire cell.
struct AtlasRegion {
	Rect2i bounds;
	bool cropped;

	[[nodiscard]] bool needs_resize() const {
		return !cropped &&
				bounds.size != Vector2i(TILE_RESOLUTION, TILE_RESOLUTION);
	}

	[[nodiscard]] std::array<int, 5> cache_key() const {
		return { bounds.position.x,
			bounds.position.y,
			bounds.size.x,
			bounds.size.y,
			needs_resize() };
	}
};

/// Reads image data that supports pixel extraction.
Result<Ref<Image>> read_texture_atlas(const Texture2D &atlas) {
	const Ref<Image> image = atlas.get_image();
	if (image.is_null() || image->is_empty()) {
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidAtlas,
				.reason = "does not contain a readable image",
				.property = "atlas_source.texture" });
	}
	if (image->is_compressed()) {
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidAtlas,
				.reason = "contains compressed image data",
				.property = "atlas_source.texture" });
	}
	return image;
}

/// Resolves the selected cell and optional crop in atlas pixel coordinates.
Result<AtlasRegion> resolve_region(
		const Image &image, const SurfaceFinishSnapshot &finish_snapshot) {
	const Vector2i grid = finish_snapshot.grid_size;
	if (grid.x <= 0 || grid.y <= 0 || image.get_width() % grid.x != 0 ||
			image.get_height() % grid.y != 0 ||
			image.get_width() / grid.x != image.get_height() / grid.y) {
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidAtlas,
				.reason = String::num_int64(image.get_width()) +
						String::utf8(" × ") +
						String::num_int64(image.get_height()) +
						" image must divide into square cells in a positive "
						"grid, received " +
						String::num_int64(grid.x) + String::utf8(" × ") +
						String::num_int64(grid.y),
				.property = "atlas_source.grid_size" });
	}
	if (finish_snapshot.cell < 0 || finish_snapshot.cell / grid.x >= grid.y) {
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidRegion,
				.reason = String::num_int64(finish_snapshot.cell) +
						" is outside the " + String::num_int64(grid.x) +
						String::utf8(" × ") + String::num_int64(grid.y) +
						" grid",
				.property = "cell" });
	}

	const Vector2i size(
			image.get_width() / grid.x, image.get_height() / grid.y);
	const Vector2i position(finish_snapshot.cell % grid.x * size.x,
			finish_snapshot.cell / grid.x * size.y);
	const Rect2i crop = finish_snapshot.region;
	if (crop == Rect2i{}) {
		return AtlasRegion{ .bounds = Rect2i(position, size),
			.cropped = false };
	}
	if (crop.position.x < 0 || crop.position.y < 0 || crop.size.x <= 0 ||
			crop.size.y <= 0 || crop.position.x > size.x - crop.size.x ||
			crop.position.y > size.y - crop.size.y) {
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidRegion,
				.reason = String(crop) + " must fit inside cell " +
						String::num_int64(finish_snapshot.cell) + " of size " +
						String(size),
				.property = "region" });
	}

	return AtlasRegion{ .bounds = Rect2i(position + crop.position, crop.size),
		.cropped = true };
}

/// Return a texture only after all required image operations succeed.
Result<Ref<ImageTexture>> extract_region(
		const Image &image, const AtlasRegion &region) {
	const auto extraction_failed = [&region](const char *reason) {
		return std::unexpected(Failure{
				.code = DiagnosticCode::TextureExtractionFailed,
				.reason = String(reason) + " for atlas pixels " +
						String(region.bounds),
		});
	};
	const Ref<Image> tile = image.get_region(region.bounds);
	if (tile.is_null() || tile->is_empty() ||
			tile->get_size() != region.bounds.size) {
		return extraction_failed("could not extract the selected image");
	}
	if (region.needs_resize()) {
		tile->resize(
				TILE_RESOLUTION, TILE_RESOLUTION, Image::INTERPOLATE_NEAREST);
		if (tile->get_size() != Vector2i(TILE_RESOLUTION, TILE_RESOLUTION)) {
			return extraction_failed("could not resize the image");
		}
	}
	if (tile->generate_mipmaps() != OK) {
		return extraction_failed("could not generate mipmaps");
	}
	const auto texture = ImageTexture::create_from_image(tile);
	if (texture.is_null() || texture->get_width() != tile->get_width() ||
			texture->get_height() != tile->get_height()) {
		return extraction_failed("could not create the texture");
	}
	return texture;
}

} // namespace

AtlasCache::CachedAtlas::CachedAtlas(const Ref<Texture2D> &source) :
		texture(source), image(read_texture_atlas(*source.ptr())) {
}

Result<Ref<ImageTexture>> AtlasCache::resolve_texture(
		const SurfaceFinishSnapshot &finish) {
	if (finish.atlas_texture.is_null()) {
		if (finish.missing_texture_source_id == 0) {
			return Ref<ImageTexture>{};
		}
		return std::unexpected(Failure{ .code = DiagnosticCode::InvalidAtlas,
				.reason = "has no texture assigned",
				.property = "atlas_source.texture" });
	}

	auto &atlas = atlases_.try_emplace(finish.atlas_texture.ptr(),
								  finish.atlas_texture)
						  .first->second;
	atlas.used = true;
	if (!atlas.image) {
		return std::unexpected(atlas.image.error());
	}

	const Image &image = *atlas.image->ptr();
	const auto region = resolve_region(image, finish);
	if (!region) {
		return std::unexpected(region.error());
	}
	const auto key = region->cache_key();
	if (const auto cached = atlas.regions.find(key);
			cached != atlas.regions.end()) {
		return cached->second;
	}
	// An inherited finish must see the same result as the original. The
	// same pixels may be selected by a whole cell or an explicit crop.
	auto failed = atlas.failed_regions.find(key);
	if (failed == atlas.failed_regions.end()) {
		const auto texture = extract_region(image, *region);
		if (texture) {
			atlas.regions.emplace(key, *texture);
			return texture;
		}
		failed = atlas.failed_regions.emplace(key, texture.error()).first;
	}
	Failure failure = failed->second;
	failure.property = region->cropped ? "region" : "cell";
	return std::unexpected(failure);
}

void AtlasCache::finish_generation() {
	for (auto it = atlases_.begin(); it != atlases_.end();) {
		auto &atlas = it->second;
		if (!atlas.used || !atlas.image) {
			it = atlases_.erase(it);
		} else {
			atlas.used = false;
			atlas.failed_regions.clear();
			++it;
		}
	}
}

void AtlasCache::clear() {
	atlases_.clear();
}

} // namespace octopath_gond::materials
