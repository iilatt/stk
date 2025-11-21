struct Steam {
	enum class Error {
		None,
		NotRunning,
	};

	struct SteamItem {
		u64 item_id;
		i32 definition;
		u16 quantity;
		u16 flags;
	};

	struct NewItem {
		enum class Origin {
			None,
			Purchase, // "sandboxpurchase"
			External, // "external"
		};

		SteamItem steam_item;
		Origin origin;
	};

	MAYBE_AS(HSteamPipe, i32) h_steam_pipe;
	MAYBE_AS(HAuthTicket, u32) h_auth_ticket;
	ctk::ar<u8> auth_ticket;
	ctk::gar<User*> users;
	ctk::gar<NewItem> new_items;

	[[nodiscard]] Error create(this Steam& self);
	void destroy(this Steam& self);
	void update(this Steam& self, atk::D3D11* d3d11);
	User* get_user(this Steam& self, u64 user_id);
	void update_user(this Steam& self, atk::D3D11* d3d11, u64 user_id, u64 app_id, const char* name, int avatar_handle);
	void update_user_avatar(this Steam& self, atk::D3D11* d3d11, u64 user_id, int avatar_handle);
	void force_update_app(this Steam& self);
	void get_auth_ticket(this Steam& self, const char* identity);
	void cancel_auth_ticket(this Steam& self);
	u64 get_user_id(this Steam& self);
	void set_rich_presence(this Steam& self, const char* key, const char* value);
	const char* get_current_game_language(this Steam& self);
	void trigger_update_user(this Steam& self, u64 user_id, atk::D3D11* d3d11);
	void request_user_information(this Steam& self, u64 user_id, bool name_only, atk::D3D11* d3d11);
	const char* get_user_name(this Steam& self, u64 user_id);
	void open_overlay_url(this Steam& self, const char* url);
	void open_user_page(this Steam& self, u64 user_id);
	void open_app_page(this Steam& self, u32 app_id);
	void start_purchase(this Steam& self, i32 item_id, u32 item_quantity);
	void reset_achievements(this Steam& self);
	void add_dev_item(this Steam& self, i32 id, u32 quantity);
	void remove_item(this Steam& self, u64 item_id);
	void transfer_item_quantity(this Steam& self, u64 item1_id, u16 quantity, u64 item2_id);
};