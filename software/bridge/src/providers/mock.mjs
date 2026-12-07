export async function fetchMock() {
  const now = new Date().toISOString();
  return [
    {
      id: "codex",
      label: "Codex",
      state: "live",
      captured_at: now,
      plan: "plus",
      windows: [
        {
          key: "primary",
          label: "5小时",
          minutes: 300,
          used_percent: 37,
          remaining_percent: 63,
          resets_at: Math.floor(Date.now() / 1000) + 3600,
        },
        {
          key: "secondary",
          label: "7天",
          minutes: 10080,
          used_percent: 62,
          remaining_percent: 38,
          resets_at: Math.floor(Date.now() / 1000) + 86400 * 3,
        },
      ],
      usage: {
        input_tokens: 1820000,
        output_tokens: 12000,
        total_tokens: 1832000,
      },
      models: ["gpt-mock"],
      credits: { has_credits: false, unlimited: false, balance: "0" },
    },
    {
      id: "deepseek",
      label: "DeepSeek",
      state: "live",
      captured_at: now,
      available: true,
      balance: {
        currency: "CNY",
        total: "48.50",
        granted: "0.00",
        topped_up: "48.50",
      },
    },
  ];
}
