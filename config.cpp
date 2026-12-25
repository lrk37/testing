#include "includes.h"

namespace
{
	// safe json readers, these never throw on bad or missing values.
	bool ReadBool( const nlohmann::json& node, bool& out )
	{
		if ( node.is_boolean() )
		{
			out = node.get<bool>();
			return true;
		}
		if ( node.is_number_integer() || node.is_number_unsigned() )
		{
			out = node.get<int64_t>() != 0;
			return true;
		}
		return false;
	}

	bool ReadInt( const nlohmann::json& node, int& out )
	{
		if ( node.is_number_unsigned() )
		{
			out = (int)node.get<uint64_t>();
			return true;
		}
		if ( node.is_number_integer() )
		{
			out = (int)node.get<int64_t>();
			return true;
		}
		if ( node.is_number_float() )
		{
			out = (int)node.get<double>();
			return true;
		}
		return false;
	}

	bool ReadFloat( const nlohmann::json& node, float& out )
	{
		if ( node.is_number_float() )
		{
			out = (float)node.get<double>();
			return true;
		}
		if ( node.is_number_integer() )
		{
			out = (float)node.get<int64_t>();
			return true;
		}
		if ( node.is_number_unsigned() )
		{
			out = (float)node.get<uint64_t>();
			return true;
		}
		return false;
	}

	uint32_t ReadU32( const nlohmann::json& node )
	{
		if ( node.is_number_unsigned() )
			return node.get<uint32_t>();
		if ( node.is_number_integer() )
			return (uint32_t)node.get<int64_t>();
		if ( node.is_number_float() )
			return (uint32_t)node.get<double>();
		return 0;
	}

	// color, bind and paintkit values are stored as json strings holding a json array.
	nlohmann::json ParseVector( const nlohmann::json& node )
	{
		if ( !node.is_string() )
			return nlohmann::json( nlohmann::json::value_t::discarded );

		return nlohmann::json::parse( node.get_ref<const std::string&>(), nullptr, false );
	}

	bool ReadColorVector( const nlohmann::json& node, Color& out )
	{
		const nlohmann::json vec = ParseVector( node );
		if ( vec.is_discarded() || !vec.is_array() || vec.size() < 4 )
			return false;

		for ( int i = 0; i < 4; ++i )
		{
			if ( !vec[ i ].is_number() )
				return false;
		}

		out = Color(
			(int)( ReadU32( vec[ 0 ] ) & 0xff ),
			(int)( ReadU32( vec[ 1 ] ) & 0xff ),
			(int)( ReadU32( vec[ 2 ] ) & 0xff ),
			(int)( ReadU32( vec[ 3 ] ) & 0xff )
		);
		return true;
	}

	bool ReadBindVector( const nlohmann::json& node, bind_t& out )
	{
		const nlohmann::json vec = ParseVector( node );
		if ( vec.is_discarded() || !vec.is_array() || vec.size() < 2 )
			return false;

		int key = 0, mode = 0;
		if ( !ReadInt( vec[ 0 ], key ) || !ReadInt( vec[ 1 ], mode ) )
			return false;

		out = bind_t( key, mode );
		return true;
	}

	bool ReadPaintKitVector( const nlohmann::json& node, Color out[ 4 ] )
	{
		const nlohmann::json vec = ParseVector( node );
		if ( vec.is_discarded() || !vec.is_array() || vec.size() < 4 )
			return false;

		for ( int i = 0; i < 4; ++i )
		{
			if ( !vec[ i ].is_number() )
				return false;

			out[ i ] = Color( ReadU32( vec[ i ] ) );
		}
		return true;
	}

	const nlohmann::json* FindSectionEntry( const nlohmann::json& cfg, const char* section, const std::string& key )
	{
		if ( !cfg.is_object() )
			return nullptr;

		auto sec = cfg.find( section );
		if ( sec == cfg.end() || !sec->is_object() )
			return nullptr;

		auto it = sec->find( key );
		if ( it == sec->end() )
			return nullptr;

		return &( *it );
	}
}

void GRUI::InitializeConfigSystem() {
	g_Variables.Init();

	szDirectory = "C:/Grimace/Configs";

	std::error_code ec;
	if (!std::filesystem::exists(szDirectory, ec) || ec)
		std::filesystem::create_directories(szDirectory, ec);
}

void GRUI::PopulateConfigs() {
	vecConfigFiles.clear();

	std::error_code ec;
	if (!std::filesystem::exists(szDirectory, ec) || ec)
		return;

	std::filesystem::directory_iterator it(szDirectory, ec), end;
	while (!ec && it != end) {
		std::error_code file_ec;
		const bool regular = (*it).is_regular_file(file_ec);
		if (regular && !file_ec) {
			std::filesystem::path file_path((*it).path().filename().string());

			if (!file_path.has_extension() && !file_path.filename().string().empty()) // only our cfg files shouldnt have an extension
				vecConfigFiles.push_back(file_path.filename().string());
		}

		it.increment(ec);
	}

	std::sort(vecConfigFiles.begin(), vecConfigFiles.end());
}

bool SaveConfig(const std::string path) {
	nlohmann::json cfg = nlohmann::json::object();

	try {
		cfg["bools"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_bools)
			cfg["bools"][boo.first] = boo.second;

		cfg["colors"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_colors) {
			nlohmann::json sub = nlohmann::json::array();

			// fill node with all color values
			sub.push_back((int)boo.second.r());
			sub.push_back((int)boo.second.g());
			sub.push_back((int)boo.second.b());
			sub.push_back((int)boo.second.a());

			cfg["colors"][boo.first] = sub.dump();
		}

		cfg["ints"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_ints)
			cfg["ints"][boo.first] = boo.second;

		cfg["floats"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_floats)
			cfg["floats"][boo.first] = boo.second;

		cfg["binds"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_binds) {
			nlohmann::json sub = nlohmann::json::array();
			sub.push_back(boo.second.key);
			sub.push_back(boo.second.mode);

			cfg["binds"][boo.first] = sub.dump();
		}

		cfg["strings"] = nlohmann::json::object();
		for (auto& boo : g_Variables.m_strings)
			cfg["strings"][boo.first] = boo.second;

		cfg["skins"] = nlohmann::json::object();
		for (auto& info : g_skins.m_weapon_name_map) {
			if (info.set_paintkit > 0)
				cfg["skins"][std::to_string((int)info.definition_index)] = info.set_paintkit;
		}

		// iterate the real paintkit entries, never insert into saved_kits here.
		cfg["paintkits"] = nlohmann::json::object();
		for (auto& kit : g_skins.saved_kits) {
			auto info = kit.second;
			if (info.custom_col[0].rgba() != info.saved_col[0].rgba()
				|| info.custom_col[1].rgba() != info.saved_col[1].rgba()
				|| info.custom_col[2].rgba() != info.saved_col[2].rgba()
				|| info.custom_col[3].rgba() != info.saved_col[3].rgba()) {
				nlohmann::json sub = nlohmann::json::array();

				// fill node with all color values
				sub.push_back(info.custom_col[0].rgba());
				sub.push_back(info.custom_col[1].rgba());
				sub.push_back(info.custom_col[2].rgba());
				sub.push_back(info.custom_col[3].rgba());

				cfg["paintkits"][std::to_string(kit.first)] = sub.dump();
			}
		}
	}
	catch (const std::exception&) {
		return false;
	}

	std::ofstream out(path, std::ios::out | std::ios::trunc);
	if (!out.good())
		return false;

	try {
		out << cfg.dump(4);
		out.close();
	}
	catch (const std::exception&) {
		return false;
	}

	return out.good() || !out.fail();
}

bool LoadConfig(const std::string path) {
	std::ifstream in(path);
	if (!in.good())
		return false;

	nlohmann::json cfg;
	try {
		cfg = nlohmann::json::parse(in, nullptr, false);
	}
	catch (const std::exception&) {
		return false;
	}

	// empty file, broken json or wrong root type: nothing to load, do not crash.
	if (cfg.is_discarded() || !cfg.is_object())
		return false;

	for (auto& boo : g_Variables.m_bools) {
		const nlohmann::json* node = FindSectionEntry(cfg, "bools", boo.first);
		if (!node)
			continue;

		bool value;
		if (ReadBool(*node, value))
			boo.second = value;
	}

	for (auto& boo : g_Variables.m_colors) {
		const nlohmann::json* node = FindSectionEntry(cfg, "colors", boo.first);
		if (!node)
			continue;

		Color value;
		if (ReadColorVector(*node, value))
			boo.second = value;
	}

	for (auto& boo : g_Variables.m_binds) {
		const nlohmann::json* node = FindSectionEntry(cfg, "binds", boo.first);
		if (!node)
			continue;

		bind_t value;
		if (ReadBindVector(*node, value))
			boo.second = value;
	}

	for (auto& boo : g_Variables.m_ints) {
		const nlohmann::json* node = FindSectionEntry(cfg, "ints", boo.first);
		if (!node)
			continue;

		int value;
		if (ReadInt(*node, value))
			boo.second = value;
	}

	for (auto& boo : g_Variables.m_floats) {
		const nlohmann::json* node = FindSectionEntry(cfg, "floats", boo.first);
		if (!node)
			continue;

		float value;
		if (ReadFloat(*node, value))
			boo.second = value;
	}

	for (auto& boo : g_Variables.m_strings) {
		const nlohmann::json* node = FindSectionEntry(cfg, "strings", boo.first);
		if (!node || !node->is_string())
			continue;

		boo.second = node->get<std::string>();
	}

	for (auto& info : g_skins.m_weapon_name_map) {
		const std::string key = std::to_string((int)info.definition_index);
		const nlohmann::json* node = FindSectionEntry(cfg, "skins", key);
		if (!node)
			continue;

		int value;
		if (ReadInt(*node, value) && value >= 0)
			info.set_paintkit = value;
	}

	auto paintkits = cfg.find("paintkits");
	if (paintkits != cfg.end() && paintkits->is_object()) {
		for (auto it = paintkits->begin(); it != paintkits->end(); ++it) {
			int id = 0;
			try {
				id = std::stoi(it.key());
			}
			catch (const std::exception&) {
				continue;
			}

			// only update real loaded paintkits, never insert into the map.
			auto kit = g_skins.saved_kits.find(id);
			if (kit == g_skins.saved_kits.end())
				continue;

			Color cols[4];
			if (!ReadPaintKitVector(it.value(), cols))
				continue;

			for (int i = 0; i < 4; ++i)
				kit->second.custom_col[i] = cols[i];
		}
	}

	in.close();
	return true;
}

bool CreateConfig(const std::string path) {
	std::error_code ec;
	if (std::filesystem::exists(path, ec) && !ec)
		return false; // never truncate an existing config.

	// start the new config with the current settings so it is valid to load.
	if (!SaveConfig(path))
		return false;

	return std::filesystem::exists(path, ec) && !ec;
}

void GRUI::ManageConfig(const char* pFileName, CfgManageType_t nType) {
	if (!pFileName || !*pFileName)
		return;

	const auto path = szDirectory + "/" + pFileName;

	switch (nType) {
	case CFG_SAVE:
		if (SaveConfig(path))
			g_notify.add(tfm::format("saved config %s\n", pFileName));
		else
			g_notify.add(tfm::format("failed to save config %s\n", pFileName));
		break;
	case CFG_LOAD:
		if (LoadConfig(path))
			g_notify.add(tfm::format("loaded config %s\n", pFileName));
		else
			g_notify.add(tfm::format("failed to load config %s\n", pFileName));
		break;
	case CFG_CREATE:
		if (strpbrk(pFileName, "/\\:"))
			break;

		if (CreateConfig(path))
			g_notify.add(tfm::format("created config %s\n", pFileName));
		else
			g_notify.add(tfm::format("failed to create config %s\n", pFileName));
		break;
	case CFG_DELETE:
	{
		std::error_code ec;
		std::filesystem::remove(path, ec);
		break;
	}
	}
}
