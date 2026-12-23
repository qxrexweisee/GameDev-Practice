
using Godot;

public partial class UI : Control
{
	private Player _player;

	private ProgressBar _healthBar;
	private Label _healthLabel;

	private ProgressBar _shieldBar;
	private Label _shieldLabel;

	public override void _Ready()
	{
		_player = GetParent().GetNode<Player>("Player");

		_healthBar = GetNode<ProgressBar>(
            "CanvasLayer/HP_DP/health_bar"
		);

		_healthLabel = GetNode<Label>(
            "CanvasLayer/HP_DP/health_label"
		);

		_shieldBar = GetNode<ProgressBar>(
            "CanvasLayer/HP_DP/shield_bar"
		);

		_shieldLabel = GetNode<Label>(
            "CanvasLayer/HP_DP/shield_label"
		);

		// Подписка на события Player
		_player.HealthChanged += UpdateHealth;
		_player.ShieldChanged += UpdateShield;

		// Первоначальное обновление интерфейса
		UpdateHealth(_player.Health, _player.MaxHealth);
		UpdateShield(_player.Shield, 100);
	}

	private void UpdateHealth(int current, int max)
	{
		_healthBar.MaxValue = max;
		_healthBar.Value = current;

		_healthLabel.Text = $"{current} HP";
	}

	private void UpdateShield(int current, int max)
	{
		_shieldBar.MaxValue = max;
		_shieldBar.Value = current;

		_shieldLabel.Text = $"{current} SH";
	}

	public override void _ExitTree()
	{
		if (_player != null)
		{
			_player.HealthChanged -= UpdateHealth;
			_player.ShieldChanged -= UpdateShield;
		}
	}
}
