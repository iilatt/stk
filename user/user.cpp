void User::create(this auto& self, u64 id, u64 app_id, const char* name, int avatar_handle) {
	self.id = id;
	self.app_id = app_id;
	self.name = AR_STR(name).clone();
	self.avatar_handle = 0;
	self.avatar_texture.create();
	self.version = 1;
}

void User::destroy(this auto& self) {
	self.name.destroy();
	self.avatar_texture.destroy();
}

void User::update_avatar(this auto& self, atk::D3D11* d3d11, int avatar_handle) {
	if (self.avatar_handle == avatar_handle) {
		return;
	}
	u32 width;
	u32 height;
	if (::SteamAPI_ISteamUtils_GetImageSize(::SteamUtils(), avatar_handle, &width, &height) == false) {
		return;
	}
	size_t buffer_size = width * height * 4;
	u8* avatar_data = ctk::alloc_space<u8>(buffer_size);
	if (::SteamAPI_ISteamUtils_GetImageRGBA(::SteamUtils(), avatar_handle, avatar_data, (int)buffer_size) == false) {
		ctk::mem_free(avatar_data);
		return;
	}
	self.avatar_handle = avatar_handle;
	self.avatar_texture.destroy();
	self.avatar_texture.create_from_bitmap(d3d11, avatar_data, ctk::v2i((i32)width, (i32)height), atk::D3D11::DXGIFormat::R8G8B8A8_UNORM, 4, true);
	ctk::mem_free(avatar_data);
	self.version += 1;
}