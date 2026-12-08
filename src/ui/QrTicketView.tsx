import React from 'react';
import { IssuedTicket } from '../domain/types';
import { renderQrSvg } from '../domain/qr';
import { exportTicketPdfBytes } from '../domain/pdfExport';

interface Props {
  ticket: IssuedTicket;
}

export function QrTicketView({ ticket }: Props) {
  const svgMarkup = renderQrSvg(ticket.qrPayload, 168);

  const handleDownloadPdf = () => {
    const bytes = exportTicketPdfBytes(ticket);
    const blob = new Blob([bytes], { type: 'application/pdf' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = `${ticket.id}.pdf`;
    a.click();
    URL.revokeObjectURL(url);
  };

  return (
    <article className="ticket-card" style={{ border: '1px solid #cbd5e1', borderRadius: 8, padding: 12, marginBottom: 12 }}>
      <h4 style={{ margin: '0 0 6px' }}>{ticket.eventTitle}</h4>
      <p style={{ margin: '0 0 6px' }}>
        {ticket.eventDate} · {ticket.venue} · <strong>{ticket.ticketName}</strong>
      </p>
      <p style={{ margin: '0 0 8px' }}>
        Статус: <strong>{ticket.status === 'Valid' ? 'Действителен' : 'Возвращён'}</strong>
      </p>
      <div dangerouslySetInnerHTML={{ __html: svgMarkup }} />
      <p style={{ fontSize: 12, color: '#475569', margin: '6px 0' }}>Код: {ticket.qrPayload}</p>
      <button type="button" onClick={handleDownloadPdf}>
        Скачать билет в PDF
      </button>
    </article>
  );
}
