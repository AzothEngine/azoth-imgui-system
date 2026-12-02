// Copyright (c) 2026 Ian Pike.
// SPDX-License-Identifier: LicenseRef-Azoth-Public-1.0 OR LicenseRef-Azoth-Commercial
//
// Licensed under the Azoth Public License, Version 1.0 (the "License"). You may
// not use this file except in compliance with the License. You may obtain a copy
// of the License in LICENSES/LicenseRef-Azoth-Public-1.0.txt or in a LICENSE
// file at the root of the repository or package that contains this file.
//
// Unless a Commercial License covers it, copying, modifying, distributing,
// deploying, installing, or running this file, or Training an AI System on it,
// with notice of the License accepts the License as its Section 8 provides. The
// License allows noncommercial use only, requires everything built from this
// file, including trained models and their weights, to be shared under the
// License with its source, and forbids Military Use and License Washing. Text
// and data mining of this file is reserved under Section 11.5 of the License.
//
// This file is provided "AS IS", WITHOUT WARRANTY OF ANY KIND. See the License
// for the terms governing it.
//
// Commercial licensing: ianpike98cs@gmail.com.

#pragma once

#include "azoth/base/pp/noexcept.hpp"
#include "azoth/core/export/api.hpp"
#include "azoth/core/subsystem/subsystem.hpp"
#include "azoth/imgui_system/ui_theme.hpp"
#include "azoth/rhi/core/enums.hpp"
#include "azoth/rhi/imgui/renderer.hpp"
#include "azoth/rhi/resources/descriptors.hpp"

#include <SDL3/SDL_events.h>

#include <cstdint>

namespace azo
{
	namespace rhi
	{
		class device;
		class command_list;
	} // namespace rhi

	class window_system;

	/**
	 * \brief Owns the ImGui and ImPlot contexts, with SDL3 for platform events and the RHI for rendering.
	 */
	class AZO_IMGUI_SYSTEM_API imgui_system : public subsystem
	{
	public:
		~imgui_system() override;

		[[nodiscard]] bool start_up(rhi::device device, window_system & window, rhi::format colorFormat, std::uint32_t framesInFlight);

		void shut_down();
		static void process_event(SDL_Event & event);
		static void new_frame();
		static void render_frame();
		// Upload on the main thread's lead cmdList outside rendering, after render_frame() and before graph recording of ImGui.
		void upload_textures(rhi::command_list & cmdList, std::uint32_t frameSlot);
		void render_draw_data(rhi::command_list & cmdList, std::uint32_t frameSlot);

		void set_theme(ui_theme theme);

		[[nodiscard]] ui_theme get_theme() const AZO_NOEXCEPT;

		[[nodiscard]] const char * name() const override;

	private:
		rhi::descriptor_arena m_arena;
		rhi::imgui::renderer m_renderer;
		ui_theme m_theme	   = ui_theme::eDay;
		bool m_srgbFramebuffer = false;
	};
} // namespace azo
