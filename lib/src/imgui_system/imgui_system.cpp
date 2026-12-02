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

#include "azoth/imgui_system/imgui_system.hpp"

#include "azoth/core/diagnostics/log.hpp"
#include "azoth/core/profiling.hpp"
#include "azoth/core/stl/unchecked_access.hpp"
#include "azoth/imgui_system/ui_theme.hpp"
#include "azoth/window/window_system.hpp"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <implot.h>

#include <azoth/rhi/core/enums.hpp>
#include <azoth/rhi/core/result.hpp>
#include <azoth/rhi/imgui/renderer.hpp>
#include <azoth/rhi/resources/descriptors.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

namespace
{
	AZO_LOG_CATEGORY(ImGuiRender, eInfo);

	// Day uses ink on parchment, night uses luminous ink on indigo, with shared gold and crimson.
	struct base_colors
	{
		ImVec4 line;	  // text and every drawn line: borders, separators, table rules
		ImVec4 lineFaded; // disabled text
		ImVec4 windowBg;
		ImVec4 frameBg; // inputs, menu bar, scrollbar trough, dimmed tabs
		ImVec4 popupBg;
		ImVec4 raised; // title bar, buttons, headers, tabs
		ImVec4 gold;
		ImVec4 amber;
		ImVec4 crimson;
		ImVec4 dim; // nav and modal dim ground
	};

	constexpr base_colors Day
	{
		.line	   = ImVec4(0.10f, 0.08f, 0.06f, 1.00f), // line: ink
		.lineFaded = ImVec4(0.42f, 0.38f, 0.32f, 1.00f), // lineFaded
		.windowBg  = ImVec4(0.94f, 0.91f, 0.85f, 1.00f), // windowBg: parchment
		.frameBg   = ImVec4(0.89f, 0.84f, 0.72f, 1.00f), // frameBg: deep parchment
		.popupBg   = ImVec4(0.97f, 0.95f, 0.89f, 0.99f), // popupBg: pale parchment
		.raised	   = ImVec4(0.85f, 0.79f, 0.64f, 1.00f), // raised: tan
		.gold	   = ImVec4(0.85f, 0.64f, 0.26f, 1.00f), // gold
		.amber	   = ImVec4(0.71f, 0.49f, 0.17f, 1.00f), // amber
		.crimson   = ImVec4(0.66f, 0.20f, 0.15f, 1.00f), // crimson
		.dim	   = ImVec4(0.08f, 0.11f, 0.18f, 1.00f), // dim: indigo
	};

	constexpr base_colors Night
	{
		.line	   = ImVec4(0.94f, 0.91f, 0.85f, 1.00f),	// line: parchment
		.lineFaded = ImVec4(0.54f, 0.51f, 0.46f, 1.00f),	// lineFaded: faded parchment
		.windowBg  = ImVec4(0.078f, 0.106f, 0.180f, 1.00f), // windowBg: night indigo
		.frameBg   = ImVec4(0.137f, 0.173f, 0.267f, 1.00f), // frameBg: raised night
		.popupBg   = ImVec4(0.106f, 0.137f, 0.216f, 0.99f), // popupBg: deep night panel
		.raised	   = ImVec4(0.173f, 0.208f, 0.314f, 1.00f), // raised: slate blue
		.gold	   = ImVec4(0.85f, 0.64f, 0.26f, 1.00f),	// gold
		.amber	   = ImVec4(0.71f, 0.49f, 0.17f, 1.00f),	// amber
		.crimson   = ImVec4(0.66f, 0.20f, 0.15f, 1.00f),	// crimson
		.dim	   = ImVec4(0.039f, 0.055f, 0.094f, 1.00f), // dim: near-black indigo
	};

	// Applies the engraving style. Geometry is theme-independent, colors follow the theme.
	void apply_azoth_style(azo::ui_theme theme, bool srgbFramebuffer)
	{
		AZO_PROFILE_ZONE("apply_azoth_style");
		ImGuiStyle & style = ImGui::GetStyle();

		style.WindowRounding	= 0.0f;
		style.ChildRounding		= 0.0f;
		style.FrameRounding		= 0.0f;
		style.PopupRounding		= 0.0f;
		style.ScrollbarRounding = 0.0f;
		style.GrabRounding		= 0.0f;
		style.TabRounding		= 0.0f;

		style.WindowBorderSize = 1.0f;
		style.ChildBorderSize  = 1.0f;
		style.PopupBorderSize  = 1.0f;
		style.FrameBorderSize  = 1.0f;
		style.TabBorderSize	   = 1.0f;

		style.WindowTitleAlign		  = ImVec2(0.5f, 0.5f);
		style.SeparatorTextBorderSize = 2.0f;

		// Night mode swaps the ink and parchment colors while preserving their roles.
		const base_colors & p  = (theme == azo::ui_theme::eNight) ? Night : Day;
		const ImVec4 ink	   = p.line;
		const ImVec4 inkFaded  = p.lineFaded;
		const ImVec4 parchment = p.windowBg;
		const ImVec4 parchDeep = p.frameBg;
		const ImVec4 parchPale = p.popupBg;
		const ImVec4 tan	   = p.raised;
		const ImVec4 gold	   = p.gold;
		const ImVec4 amber	   = p.amber;
		const ImVec4 crimson   = p.crimson;
		const ImVec4 indigo	   = p.dim;

		const auto withAlpha = [](ImVec4 c, float a)
		{
			c.w = a;
			return c;
		};

		auto & colors = style.Colors;

		azo::unchecked_access<ImGuiCol_Text>(colors)			 = ink;
		azo::unchecked_access<ImGuiCol_TextDisabled>(colors)	 = inkFaded;
		azo::unchecked_access<ImGuiCol_WindowBg>(colors)		 = parchment;
		azo::unchecked_access<ImGuiCol_ChildBg>(colors)			 = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		azo::unchecked_access<ImGuiCol_PopupBg>(colors)			 = parchPale;
		azo::unchecked_access<ImGuiCol_Border>(colors)			 = ink;
		azo::unchecked_access<ImGuiCol_BorderShadow>(colors)	 = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		azo::unchecked_access<ImGuiCol_FrameBg>(colors)			 = parchDeep;
		azo::unchecked_access<ImGuiCol_FrameBgHovered>(colors)	 = withAlpha(gold, 0.45f);
		azo::unchecked_access<ImGuiCol_FrameBgActive>(colors)	 = withAlpha(gold, 0.70f);
		azo::unchecked_access<ImGuiCol_TitleBg>(colors)			 = tan;
		azo::unchecked_access<ImGuiCol_TitleBgActive>(colors)	 = amber;
		azo::unchecked_access<ImGuiCol_TitleBgCollapsed>(colors) = withAlpha(parchment, 0.75f);
		azo::unchecked_access<ImGuiCol_MenuBarBg>(colors)		 = parchDeep;

		azo::unchecked_access<ImGuiCol_ScrollbarBg>(colors)			 = withAlpha(parchDeep, 0.50f);
		azo::unchecked_access<ImGuiCol_ScrollbarGrab>(colors)		 = withAlpha(ink, 0.35f);
		azo::unchecked_access<ImGuiCol_ScrollbarGrabHovered>(colors) = withAlpha(ink, 0.55f);
		azo::unchecked_access<ImGuiCol_ScrollbarGrabActive>(colors)	 = amber;

		azo::unchecked_access<ImGuiCol_CheckMark>(colors)		   = crimson;
		azo::unchecked_access<ImGuiCol_CheckboxSelectedBg>(colors) = withAlpha(gold, 0.35f);
		azo::unchecked_access<ImGuiCol_SliderGrab>(colors)		   = amber;
		azo::unchecked_access<ImGuiCol_SliderGrabActive>(colors)   = crimson;
		azo::unchecked_access<ImGuiCol_InputTextCursor>(colors)	   = ink;

		azo::unchecked_access<ImGuiCol_Button>(colors)		  = tan;
		azo::unchecked_access<ImGuiCol_ButtonHovered>(colors) = gold;
		azo::unchecked_access<ImGuiCol_ButtonActive>(colors)  = amber;

		azo::unchecked_access<ImGuiCol_Header>(colors)		  = withAlpha(tan, 0.80f);
		azo::unchecked_access<ImGuiCol_HeaderHovered>(colors) = withAlpha(gold, 0.80f);
		azo::unchecked_access<ImGuiCol_HeaderActive>(colors)  = amber;

		azo::unchecked_access<ImGuiCol_Separator>(colors)		 = withAlpha(ink, 0.50f);
		azo::unchecked_access<ImGuiCol_SeparatorHovered>(colors) = withAlpha(amber, 0.78f);
		azo::unchecked_access<ImGuiCol_SeparatorActive>(colors)	 = amber;

		azo::unchecked_access<ImGuiCol_ResizeGrip>(colors)		  = withAlpha(ink, 0.20f);
		azo::unchecked_access<ImGuiCol_ResizeGripHovered>(colors) = withAlpha(gold, 0.67f);
		azo::unchecked_access<ImGuiCol_ResizeGripActive>(colors)  = amber;

		azo::unchecked_access<ImGuiCol_TabHovered>(colors)				  = gold;
		azo::unchecked_access<ImGuiCol_Tab>(colors)						  = withAlpha(tan, 0.85f);
		azo::unchecked_access<ImGuiCol_TabSelected>(colors)				  = parchment;
		azo::unchecked_access<ImGuiCol_TabSelectedOverline>(colors)		  = crimson;
		azo::unchecked_access<ImGuiCol_TabDimmed>(colors)				  = withAlpha(parchDeep, 0.80f);
		azo::unchecked_access<ImGuiCol_TabDimmedSelected>(colors)		  = withAlpha(parchment, 0.90f);
		azo::unchecked_access<ImGuiCol_TabDimmedSelectedOverline>(colors) = withAlpha(amber, 0.50f);

		azo::unchecked_access<ImGuiCol_PlotLines>(colors)			 = crimson;
		azo::unchecked_access<ImGuiCol_PlotLinesHovered>(colors)	 = gold;
		azo::unchecked_access<ImGuiCol_PlotHistogram>(colors)		 = amber;
		azo::unchecked_access<ImGuiCol_PlotHistogramHovered>(colors) = gold;

		azo::unchecked_access<ImGuiCol_TableHeaderBg>(colors)	  = tan;
		azo::unchecked_access<ImGuiCol_TableBorderStrong>(colors) = withAlpha(ink, 0.90f);
		azo::unchecked_access<ImGuiCol_TableBorderLight>(colors)  = withAlpha(ink, 0.45f);
		azo::unchecked_access<ImGuiCol_TableRowBg>(colors)		  = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
		azo::unchecked_access<ImGuiCol_TableRowBgAlt>(colors)	  = withAlpha(ink, 0.05f);

		azo::unchecked_access<ImGuiCol_TextLink>(colors)	   = crimson;
		azo::unchecked_access<ImGuiCol_TextSelectedBg>(colors) = withAlpha(gold, 0.35f);
		azo::unchecked_access<ImGuiCol_TreeLines>(colors)	   = withAlpha(ink, 0.40f);
		azo::unchecked_access<ImGuiCol_UnsavedMarker>(colors)  = crimson;

		azo::unchecked_access<ImGuiCol_DragDropTarget>(colors)	 = withAlpha(crimson, 0.90f);
		azo::unchecked_access<ImGuiCol_DragDropTargetBg>(colors) = withAlpha(gold, 0.25f);

		azo::unchecked_access<ImGuiCol_NavCursor>(colors)			  = amber;
		azo::unchecked_access<ImGuiCol_NavWindowingHighlight>(colors) = withAlpha(amber, 0.80f);
		azo::unchecked_access<ImGuiCol_NavWindowingDimBg>(colors)	  = withAlpha(indigo, 0.50f);
		azo::unchecked_access<ImGuiCol_ModalWindowDimBg>(colors)	  = withAlpha(indigo, 0.55f);

		if (srgbFramebuffer)
		{
			// Linearize authored colors before the swapchain encodes them to sRGB.
			const auto toLinear = [](float v)
			{
				return v <= 0.04045f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f);
			};
			std::ranges::for_each(colors,
				[toLinear](ImVec4 & color)
				{
					color.x = toLinear(color.x);
					color.y = toLinear(color.y);
					color.z = toLinear(color.z);
				});
		}
	}

} // namespace

namespace azo
{

	imgui_system::~imgui_system() = default;

	ui_theme imgui_system::get_theme() const AZO_NOEXCEPT
	{
		return m_theme;
	}

	const char * imgui_system::name() const
	{
		return "ImGuiSystem";
	}

	bool imgui_system::start_up(rhi::device device, window_system & window, rhi::format colorFormat, std::uint32_t framesInFlight)
	{
		AZO_PROFILE_ZONE("ImGuiSystem::start_up");
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();
		ImPlot::CreateContext();
		ImGui::GetIO().IniFilename = nullptr;

		m_srgbFramebuffer = (colorFormat == rhi::format::eBGRA8Srgb);
		apply_azoth_style(m_theme, m_srgbFramebuffer);

		// SDL3 is the neutral platform backend. InitForOther suits any graphics API.
		if (!ImGui_ImplSDL3_InitForOther(window.window()))
		{
			ImPlot::DestroyContext();
			ImGui::DestroyContext();
			return false;
		}

		rhi::descriptor_arena_desc arenaDesc{};
		arenaDesc.type							 = rhi::descriptor_arena_type::ePersistent;
		arenaDesc.maxSets						 = 1024;
		arenaDesc.maxDescriptors				 = 2048;
		arenaDesc.debugName						 = "imgui descriptors";
		rhi::result<rhi::descriptor_arena> arena = device.create_descriptor_arena_with_result(arenaDesc);
		if (!arena)
		{
			ImGui_ImplSDL3_Shutdown();
			ImPlot::DestroyContext();
			ImGui::DestroyContext();
			return false;
		}

		m_arena = arena.value();

		rhi::result<rhi::imgui::renderer> renderer = rhi::imgui::renderer::create(device,
			rhi::imgui::renderer_desc{
				.arena			= &m_arena,
				.colorFormat	= colorFormat,
				.framesInFlight = framesInFlight,
				.debugName		= "imgui renderer",
			});

		if (!renderer)
		{
			AZO_LOG_ERROR(ImGuiRender,
				"RHI ImGui renderer creation failed: {}",
				renderer.get_error().message != nullptr ? renderer.get_error().message : "unknown error");
			ImGui_ImplSDL3_Shutdown();
			ImPlot::DestroyContext();
			ImGui::DestroyContext();
			return false;
		}

		m_renderer = std::move(renderer).value();

		return true;
	}

	void imgui_system::shut_down()
	{
		AZO_PROFILE_ZONE("ImGuiSystem::shut_down");
		m_renderer = {};
		m_arena	   = {};
		ImGui_ImplSDL3_Shutdown();
		ImPlot::DestroyContext();
		ImGui::DestroyContext();
	}

	void imgui_system::process_event(SDL_Event & event)
	{
		ImGui_ImplSDL3_ProcessEvent(&event);
	}

	void imgui_system::new_frame()
	{
		AZO_PROFILE_ZONE("ImGuiSystem::new_frame");
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();
	}

	void imgui_system::render_frame()
	{
		AZO_PROFILE_ZONE("ImGuiSystem::render_frame");
		ImGui::Render();
	}

	void imgui_system::upload_textures(rhi::command_list & cmdList, std::uint32_t frameSlot)
	{
		AZO_PROFILE_ZONE("ImGuiSystem::upload_textures");
		const ImDrawData * drawData = ImGui::GetDrawData();
		if (drawData == nullptr)
		{
			return;
		}

		rhi::error error{};
		if (!m_renderer.update_textures(cmdList, *drawData, frameSlot, error))
		{
			AZO_LOG_ERROR(ImGuiRender, "ImGui texture upload failed: {}", error.message != nullptr ? error.message : "unknown error");
		}
	}

	void imgui_system::render_draw_data(rhi::command_list & cmdList, std::uint32_t frameSlot)
	{
		AZO_PROFILE_ZONE("ImGuiSystem::render_draw_data");
		const ImDrawData * drawData = ImGui::GetDrawData();
		if (drawData == nullptr)
		{
			return;
		}

		rhi::error error{};
		if (!m_renderer.record(cmdList, *drawData, frameSlot, error))
		{
			AZO_LOG_ERROR(ImGuiRender, "ImGui draw recording failed: {}", error.message != nullptr ? error.message : "unknown error");
		}
	}

	void imgui_system::set_theme(ui_theme theme)
	{
		m_theme = theme;
		apply_azoth_style(m_theme, m_srgbFramebuffer);
	}

} // namespace azo
