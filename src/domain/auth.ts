import { UserSession } from './types';

export const SESSION_TTL_MS = 24 * 60 * 60 * 1000;

export function loginVisitor(
  emailInput: string,
  passwordInput: string,
  nowMs: number = Date.now(),
): UserSession {
  const email = emailInput.trim().toLowerCase();
  if (!email || !email.includes('@')) {
    throw new Error('Введите корректный e-mail');
  }
  if (passwordInput.trim().length < 4) {
    throw new Error('Пароль должен содержать минимум 4 символа');
  }

  const localPart = email.split('@')[0] || 'visitor';
  const payload = `${email}:${nowMs}`;
  const encoded =
    typeof btoa === 'function'
      ? btoa(payload)
      : Buffer.from(payload).toString('base64');

  return {
    userId: `usr-${localPart}`,
    email,
    name: localPart.charAt(0).toUpperCase() + localPart.slice(1),
    token: `jwt.mock.${encoded}`,
    expiresAt: new Date(nowMs + SESSION_TTL_MS).toISOString(),
  };
}

export function isSessionValid(session: UserSession | null, nowMs: number = Date.now()): boolean {
  if (!session || !session.token) return false;
  return Date.parse(session.expiresAt) > nowMs;
}
