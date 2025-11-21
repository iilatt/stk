struct User {
	u64 id;
	u64 app_id;
	ctk::ar<u8> name;
	int avatar_handle;
	atk::Texture avatar_texture;
	u32 version;

	void create(this auto& self, u64 id, u64 app_id, const char* name, int avatar_handle);
	void destroy(this auto& self);
	void update_avatar(this auto& self, atk::D3D11* d3d11, int avatar_handle);
};