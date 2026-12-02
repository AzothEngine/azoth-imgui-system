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
#include "azoth/imgui_system/ui_theme.hpp"

#include <gtest/gtest.h>
#include <imgui.h>

#include <string_view>

namespace
{
	class ImGuiSystemTheme : public testing::Test
	{
	protected:
		void SetUp() override
		{
			m_context = ImGui::CreateContext();
		}

		void TearDown() override
		{
			ImGui::DestroyContext(m_context);
		}

	private:
		ImGuiContext * m_context = nullptr;
	};

	void expect_color(const ImVec4 & actual, float r, float g, float b)
	{
		EXPECT_FLOAT_EQ(actual.x, r);
		EXPECT_FLOAT_EQ(actual.y, g);
		EXPECT_FLOAT_EQ(actual.z, b);
	}
} // namespace

TEST(ImGuiSystem, StartsOnTheDayTheme)
{
	const azo::imgui_system system;
	EXPECT_EQ(system.get_theme(), azo::ui_theme::eDay);
	EXPECT_EQ(std::string_view(system.name()), "ImGuiSystem");
}

TEST_F(ImGuiSystemTheme, NightSwapsInkAndParchment)
{
	azo::imgui_system system;
	system.set_theme(azo::ui_theme::eNight);

	EXPECT_EQ(system.get_theme(), azo::ui_theme::eNight);
	const ImGuiStyle & style = ImGui::GetStyle();
	expect_color(style.Colors[ImGuiCol_WindowBg], 0.078f, 0.106f, 0.180f);
	expect_color(style.Colors[ImGuiCol_Text], 0.94f, 0.91f, 0.85f);
	EXPECT_EQ(style.WindowRounding, 0.0f);
}

TEST_F(ImGuiSystemTheme, DayRestoresParchment)
{
	azo::imgui_system system;
	system.set_theme(azo::ui_theme::eNight);
	system.set_theme(azo::ui_theme::eDay);

	EXPECT_EQ(system.get_theme(), azo::ui_theme::eDay);
	const ImGuiStyle & style = ImGui::GetStyle();
	expect_color(style.Colors[ImGuiCol_WindowBg], 0.94f, 0.91f, 0.85f);
	expect_color(style.Colors[ImGuiCol_Text], 0.10f, 0.08f, 0.06f);
	expect_color(style.Colors[ImGuiCol_CheckMark], 0.66f, 0.20f, 0.15f);
}
